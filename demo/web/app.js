const input = document.querySelector("#value");
const status = document.querySelector("#status");
const count = document.querySelector("#tree-count");
const svg = document.querySelector("#tree");
const emptyState = document.querySelector("#empty-state");
const stepDelay = document.querySelector("#step-delay");
const delayLabel = document.querySelector("#delay-label");
const svgNamespace = "http://www.w3.org/2000/svg";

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
  clear: () => "清空树"
};

function setStatus(message, isError = false) {
  status.textContent = message;
  status.classList.toggle("is-error", isError);
}

function waitForStep() {
  return new Promise((resolve) => {
    window.setTimeout(resolve, Number(stepDelay.value));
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
  svg.replaceChildren();
  count.textContent = `${snapshot.size} 个节点`;
  emptyState.hidden = snapshot.root !== null;

  if (!snapshot.root) {
    svg.setAttribute("width", "0");
    svg.setAttribute("height", "0");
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
      svg.append(svgElement("line", {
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
    svg.append(circle, label);
  }

  svg.setAttribute("viewBox", `0 0 ${width} ${height}`);
  svg.setAttribute("width", width);
  svg.setAttribute("height", height);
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

document.querySelectorAll("[data-operation]").forEach((button) => {
  button.addEventListener("click", () => submitOperation(button.dataset.operation));
});

document.querySelector("#clear").addEventListener("click", () => submitOperation("clear"));
stepDelay.addEventListener("input", () => {
  delayLabel.value = `${(Number(stepDelay.value) / 1000).toFixed(1)} 秒`;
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
