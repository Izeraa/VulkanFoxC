// WolfStorm attributes: htmlatt, styleatt, scriptatt, dockatt
function att(el, group, fields) {
  el.core[group] = Object.assign({}, el.core[group], fields);
}
const htmlatt = (el, f) => att(el, 'htmlatt', f);
const styleatt = (el, f) => att(el, 'styleatt', f);
const scriptatt = (el, f) => att(el, 'scriptatt', f);
const dockatt = (el, f) => att(el, 'dockatt', f);
module.exports = { htmlatt, styleatt, scriptatt, dockatt };
