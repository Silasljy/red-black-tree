const input = document.querySelector("#value");
const status = document.querySelector("#status");
const count = document.querySelector("#tree-count");
const svg = document.querySelector("#tree");
const emptyState = document.querySelector("#empty-state");
const stepDelay = document.querySelector("#step-delay");
const delayLabel = document.querySelector("#delay-label");
const caseSelect = document.querySelector("#case-select");
const casePlayButton = document.querySelector("#play-case");
const caseAction = document.querySelector("#case-action");
const caseDescription = document.querySelector("#case-description");
const caseStatus = document.querySelector("#case-status");
const caseSvg = document.querySelector("#case-tree");
const caseCount = document.querySelector("#case-tree-count");
const caseEmptyState = document.querySelector("#case-empty-state");
const caseStepDelay = document.querySelector("#case-step-delay");
const caseDelayLabel = document.querySelector("#case-delay-label");
const svgNamespace = "http://www.w3.org/2000/svg";
const scenariosById = new Map();
let loadedScenario = null;
let scenarioRequestId = 0;

const stepDescriptions = {
  visit: (focus) => `查找经过 ${focus}`,
  found: (focus) => `找到 ${focus}`,
  "not-found": () => "未找到",
  insert: (focus) => `插入 ${focus}`,
  recolor: (focus) => `调整 ${focus} 的颜色`,
  "rotate-left": (focus) => `左旋，将 ${focus} 提升`,
  "rotate-right": (focus) => `右旋，将 ${focus} 提升`,
  replace: (focus) => `替换节点 ${focus}`,
  swap: (focus) => `与前驱节点 ${focus} 交换位置`,
  erase: (focus) => focus === null ? "删除节点" : `删除节点 ${focus}`,
  clear: () => "清空树",
  "insert-case-ll": () => "插入修复：LL（左左）",
  "insert-case-rr": () => "插入修复：RR（右右）",
  "insert-case-lr": () => "插入修复：LR（左右）",
  "insert-case-rl": () => "插入修复：RL（右左）",
  "insert-case-uncle-red": () => "插入修复：红叔叔变色",
  "erase-degree-0": () => "删除策略：移除度为 0 的叶节点",
  "erase-degree-1": () => "删除策略：度为 1，子节点接替",
  "erase-degree-2": () => "删除策略：度为 2，前驱节点替换",
  "delete-case-outer-red-right": () => "删除修复：黑兄弟，右侧外侄为红",
  "delete-case-outer-red-left": () => "删除修复：黑兄弟，左侧外侄为红",
  "delete-case-inner-red-right": () => "删除修复：黑兄弟，右侧内侄为红",
  "delete-case-inner-red-left": () => "删除修复：黑兄弟，左侧内侄为红",
  "delete-case-red-parent-no-red-nephews": () => "删除修复：无红侄，父节点为红",
  "delete-case-black-parent-no-red-nephews": () => "删除修复：无红侄，黑高缺失向上传递",
  "delete-case-red-sibling": () => "删除修复：红兄弟，先旋转并交换颜色"
};

function setStatus(message, isError = false) {
  status.textContent = message;
  status.classList.toggle("is-error", isError);
}

function setCaseStatus(message, isError = false) {
  caseStatus.textContent = message;
  caseStatus.classList.toggle("is-error", isError);
}

function waitForStep(delayControl = stepDelay) {
  return new Promise((resolve) => {
    window.setTimeout(resolve, Number(delayControl.value));
  });
}

async function playTrace(events, snapshot, focus, operation, value, result) {
  if (events.length === 0) {
    render(snapshot, focus);
  } else {
    for (let index = 0; index < events.length; index += 1) {
      const event = events[index];
      render(event.snapshot, event.focus);
      setStatus(`${index + 1}/${events.length} · ${stepDescriptions[event.action](event.focus)}`);
      if (index + 1 < events.length) await waitForStep();
    }
    render(snapshot, focus);
  }
  setStatus(describeResult(operation, value, result));
}

function svgElement(name, attributes) {
  const element = document.createElementNS(svgNamespace, name);
  for (const [key, value] of Object.entries(attributes)) {
    element.setAttribute(key, value);
  }
  return element;
}

function render(snapshot, focus) {
  renderTree(svg, count, emptyState, snapshot, focus);
}

function renderTree(treeSvg, treeCount, treeEmptyState, snapshot, focus) {
  treeSvg.replaceChildren();
  treeCount.textContent = `${snapshot.size} 个节点`;
  treeEmptyState.hidden = snapshot.root !== null;

  if (!snapshot.root) {
    treeSvg.setAttribute("width", "0");
    treeSvg.setAttribute("height", "0");
    return;
  }

  const nodes = [];
  let order = 0;
  let deepest = 0;

  function place(node, depth) {
    if (!node) return null;
    deepest = Math.max(deepest, depth);
    const left = place(node.left, depth + 1);
    const current = {
      data: node,
      x: order++,
      y: depth
    };
    const right = place(node.right, depth + 1);
    current.left = left;
    current.right = right;
    nodes.push(current);
    return current;
  }

  const root = place(snapshot.root, 0);
  const width = Math.max(560, (snapshot.size - 1) * 82 + 100);
  const height = Math.max(300, deepest * 82 + 100);
  const startX = (width - (snapshot.size - 1) * 82) / 2;
  const radius = 23;

  function drawEdges(node) {
    if (!node) return;
    for (const child of [node.left, node.right]) {
      if (!child) continue;
      treeSvg.append(svgElement("line", {
        class: "tree-edge",
        x1: startX + node.x * 82,
        y1: 42 + node.y * 82 + radius,
        x2: startX + child.x * 82,
        y2: 42 + child.y * 82 - radius
      }));
      drawEdges(child);
    }
  }

  drawEdges(root);
  for (const node of nodes) {
    const x = startX + node.x * 82;
    const y = 42 + node.y * 82;
    const circle = svgElement("circle", {
      class: `tree-node ${node.data.color === "red" ? "is-red" : "is-black"}${node.data.key === focus ? " is-focused" : ""}`,
      cx: x,
      cy: y,
      r: radius
    });
    const label = svgElement("text", {
      class: "tree-label",
      x,
      y
    });
    label.textContent = String(node.data.key);
    treeSvg.append(circle, label);
  }

  treeSvg.setAttribute("viewBox", `0 0 ${width} ${height}`);
  treeSvg.setAttribute("width", width);
  treeSvg.setAttribute("height", height);
}

function describeResult(operation, value, result) {
  if (operation === "insert") {
    return result.inserted ? `已插入 ${value}` : `${value} 已存在`;
  }
  if (operation === "erase") {
    return result.erased ? `已删除 ${value}` : `未找到 ${value}`;
  }
  if (operation === "find") {
    return result.found ? `找到 ${value}` : `未找到 ${value}`;
  }
  return `已清空 ${result.cleared} 个节点`;
}

async function submitOperation(operation) {
  const params = new URLSearchParams({ op: operation });
  let value = null;
  if (operation !== "clear") {
    const raw = input.value.trim();
    value = Number(raw);
    if (!raw || !Number.isInteger(value) || value < -2147483648 || value > 2147483647) {
      setStatus("请输入 32 位整数。", true);
      input.focus();
      return;
    }
    params.set("value", String(value));
    input.value = "";
  }

  const buttons = [...document.querySelectorAll("button")];
  buttons.forEach((button) => { button.disabled = true; });
  try {
    const response = await fetch(`/api/operation?${params}`, { method: "POST" });
    const data = await response.json();
    if (!response.ok) throw new Error(data.error || "请求失败");
    await playTrace(data.result.trace || [], data.snapshot, data.focus, operation, value, data.result);
  } catch (error) {
    setStatus(error.message || "无法连接本地服务。", true);
  } finally {
    buttons.forEach((button) => { button.disabled = false; });
  }
}

function updateCaseDescription() {
  const scenario = scenariosById.get(caseSelect.value);
  if (!scenario) {
    caseAction.textContent = "";
    caseDescription.textContent = "";
    return;
  }
  const action = scenario.operation === "insert" ? "插入" : "删除";
  caseAction.textContent = `初始树上将${action} ${scenario.value}`;
  caseDescription.textContent = scenario.description;
}

async function loadScenarioPreview() {
  const scenarioId = caseSelect.value;
  const requestId = ++scenarioRequestId;
  loadedScenario = null;
  casePlayButton.disabled = true;
  updateCaseDescription();
  renderTree(caseSvg, caseCount, caseEmptyState, { size: 0, root: null }, null);
  setCaseStatus("加载初始树…");

  try {
    const response = await fetch(`/api/scenario?id=${encodeURIComponent(scenarioId)}`, { method: "POST" });
    const data = await response.json();
    if (!response.ok) throw new Error(data.error || "无法读取案例初始树。");
    if (requestId !== scenarioRequestId) return;

    loadedScenario = { id: scenarioId, data };
    renderTree(caseSvg, caseCount, caseEmptyState, data.initialSnapshot, null);
    setCaseStatus("");
  } catch (error) {
    if (requestId === scenarioRequestId) {
      setCaseStatus(error.message || "无法读取案例初始树。", true);
    }
  } finally {
    if (requestId === scenarioRequestId) {
      casePlayButton.disabled = false;
    }
  }
}

async function loadScenarios() {
  try {
    const response = await fetch("/api/scenarios");
    const data = await response.json();
    if (!response.ok) throw new Error(data.error || "无法读取操作案例。");

    caseSelect.replaceChildren();
    let activeGroup = null;
    let activeCategory = "";
    for (const scenario of data.scenarios) {
      scenariosById.set(scenario.id, scenario);
      if (scenario.category !== activeCategory) {
        activeCategory = scenario.category;
        activeGroup = document.createElement("optgroup");
        activeGroup.label = activeCategory;
        caseSelect.append(activeGroup);
      }
      const option = document.createElement("option");
      option.value = scenario.id;
      option.textContent = scenario.title;
      activeGroup.append(option);
    }

    if (scenariosById.size === 0) throw new Error("没有可播放的操作案例。");
    caseSelect.disabled = false;
    await loadScenarioPreview();
  } catch (error) {
    setCaseStatus(error.message || "无法读取操作案例。", true);
  }
}

async function playScenario() {
  const scenarioId = caseSelect.value;
  if (!loadedScenario || loadedScenario.id !== scenarioId) {
    await loadScenarioPreview();
    if (!loadedScenario || loadedScenario.id !== scenarioId) return;
  }
  casePlayButton.disabled = true;
  caseSelect.disabled = true;
  try {
    const data = loadedScenario.data;

    const events = data.trace || [];
    if (events.length === 0) {
      renderTree(caseSvg, caseCount, caseEmptyState, data.snapshot, data.focus);
    } else {
      for (let index = 0; index < events.length; index += 1) {
        const event = events[index];
        renderTree(caseSvg, caseCount, caseEmptyState, event.snapshot, event.focus);
        setCaseStatus(`${index + 1}/${events.length} · ${stepDescriptions[event.action](event.focus)}`);
        if (index + 1 < events.length) await waitForStep(caseStepDelay);
      }
      renderTree(caseSvg, caseCount, caseEmptyState, data.snapshot, data.focus);
    }
    setCaseStatus(`完成：${data.title}`);
  } catch (error) {
    setCaseStatus(error.message || "无法连接本地服务。", true);
  } finally {
    casePlayButton.disabled = false;
    caseSelect.disabled = false;
  }
}

document.querySelectorAll("[data-operation]").forEach((button) => {
  button.addEventListener("click", () => submitOperation(button.dataset.operation));
});

document.querySelector("#clear").addEventListener("click", () => submitOperation("clear"));
caseSelect.addEventListener("change", loadScenarioPreview);
casePlayButton.addEventListener("click", playScenario);
stepDelay.addEventListener("input", () => {
  delayLabel.value = `${(Number(stepDelay.value) / 1000).toFixed(1)} 秒`;
});
caseStepDelay.addEventListener("input", () => {
  caseDelayLabel.value = `${(Number(caseStepDelay.value) / 1000).toFixed(1)} 秒`;
});
input.addEventListener("keydown", (event) => {
  if (event.key === "Enter") submitOperation("insert");
});

fetch("/api/state")
  .then((response) => {
    if (!response.ok) throw new Error("无法读取树状态");
    return response.json();
  })
  .then((data) => render(data.snapshot, data.focus))
  .catch((error) => setStatus(error.message, true));

loadScenarios();
