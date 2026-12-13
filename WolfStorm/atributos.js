// Atributos do WolfStorm: htmlatt, styleatt, scriptatt, dockatt
function att(el, grupo, campos) {
  el.core[grupo] = Object.assign({}, el.core[grupo], campos);
}
const htmlatt = (el, c) => att(el, 'htmlatt', c);
const styleatt = (el, c) => att(el, 'styleatt', c);
const scriptatt = (el, c) => att(el, 'scriptatt', c);
const dockatt = (el, c) => att(el, 'dockatt', c);
module.exports = { htmlatt, styleatt, scriptatt, dockatt };
