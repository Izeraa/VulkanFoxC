/*
 * WolfStormSpecialElements.h — elementos especiais (VulkanFoxC)
 * Traduzido de WolfStorm/WolfStormSpecialElements.rs do VulkanFoxRUST:
 * os mesmos 34 elementos especiais, cada um com core + base +
 * campos proprios. Aqui, o registro dos nomes e o struct generico;
 * os campos proprios de cada um entram conforme forem usados,
 * espelhando os nomes do Rust.
 */
#ifndef WOLFSTORM_SPECIAL_ELEMENTS_H
#define WOLFSTORM_SPECIAL_ELEMENTS_H

#include "WolfStormElements2D.h"

typedef enum {
    SPECIAL_VIEWPORT, SPECIAL_NODEEDITOR, SPECIAL_TIMELINE, SPECIAL_COLORPICKER, SPECIAL_GRADIENTEDITOR, SPECIAL_CURVEEDITOR, SPECIAL_TEXTEDITOR, SPECIAL_PROPERTIESPANEL, SPECIAL_HIERARCHYPANEL, SPECIAL_CONSOLEPANEL, SPECIAL_TOOLBAR, SPECIAL_STATUSBAR, SPECIAL_MENUBAR, SPECIAL_CONTEXTMENU, SPECIAL_MODAL, SPECIAL_TOAST, SPECIAL_TOOLTIP, SPECIAL_POPOVER, SPECIAL_DRAWER, SPECIAL_TABS, SPECIAL_ACCORDION, SPECIAL_TREEVIEW, SPECIAL_LISTVIEW, SPECIAL_GRIDVIEW, SPECIAL_TABLEVIEW, SPECIAL_DATAGRID, SPECIAL_FORMBUILDER, SPECIAL_CHART, SPECIAL_MAP, SPECIAL_CALENDAR, SPECIAL_KANBAN, SPECIAL_CHAT, SPECIAL_TERMINAL, SPECIAL_FILEBROWSER,
    SPECIAL_COUNT
} SpecialElementTag;

typedef struct {
    SpecialElementTag tag;
    ElementCore core;
    BaseElement base;
} SpecialElement;

static inline const char *special_element_name(SpecialElementTag tag)
{
    static const char *names[] = { "Viewport", "NodeEditor", "Timeline", "ColorPicker", "GradientEditor", "CurveEditor", "TextEditor", "PropertiesPanel", "HierarchyPanel", "ConsolePanel", "Toolbar", "StatusBar", "MenuBar", "ContextMenu", "Modal", "Toast", "Tooltip", "Popover", "Drawer", "Tabs", "Accordion", "TreeView", "ListView", "GridView", "TableView", "DataGrid", "FormBuilder", "Chart", "Map", "Calendar", "Kanban", "Chat", "Terminal", "FileBrowser" };
    if (tag < 0 || tag >= SPECIAL_COUNT) return "Viewport";
    return names[tag];
}

#endif /* WOLFSTORM_SPECIAL_ELEMENTS_H */
