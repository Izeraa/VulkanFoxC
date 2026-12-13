// WolfStorm tree: an element inside another becomes a child
function child(parent, el) { parent.children.push(el); return el; }
function walk(el, fn, depth) {
  fn(el, depth || 0);
  for (const c of el.children) walk(c, fn, (depth||0)+1);
}
module.exports = { child, walk };
