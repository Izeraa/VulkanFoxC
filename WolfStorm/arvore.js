// Arvore do WolfStorm: elemento dentro de elemento vira filho
function filho(pai, el) { pai.children.push(el); return el; }
function percorrer(el, fn, profundidade) {
  fn(el, profundidade || 0);
  for (const c of el.children) percorrer(c, fn, (profundidade||0)+1);
}
module.exports = { filho, percorrer };
