/*
 * WolfStormAttributes2D.h — atributos 2D do WolfStorm (VulkanFoxC)
 * Traduzido quase 1 para 1 de WolfStorm/WolfStormAttributes2D.rs
 * do VulkanFoxRUST. String do Rust vira const char * (NULL = vazio).
 */
#ifndef WOLFSTORM_ATTRIBUTES_2D_H
#define WOLFSTORM_ATTRIBUTES_2D_H

#include <stdbool.h>
#include <stddef.h>

#define WOLFSTORM_DEFAULT_DPI 300.0f

typedef struct {
    size_t max_children, max_items, max_layers, max_id, max_text, max_action;
    size_t attr_small, attr_medium, attr_large, attr_xlarge;
    size_t css_small, css_medium, css_large, css_xlarge;
    float default_button_width, default_button_height, default_font_size;
    float default_sidebar_width, default_head_height, default_foot_height;
    float default_gap, default_padding;
} DefaultSizes;

static const DefaultSizes WOLFSTORM_DEFAULT_SIZES = {
    64, 64, 16, 128, 256, 256, 16, 32, 64, 128, 16, 32, 64, 128,
    120.0f, 40.0f, 14.0f, 200.0f, 48.0f, 32.0f, 8.0f, 8.0f
};

typedef enum { LENGTH_PX, LENGTH_PERCENT, LENGTH_VW, LENGTH_VH, LENGTH_CM } LengthUnit;

typedef struct { float value; LengthUnit unit; } Length;

static inline Length length_px(float v) { Length l = {v, LENGTH_PX}; return l; }
static inline Length length_percent(float v) { Length l = {v, LENGTH_PERCENT}; return l; }
static inline Length length_vw(float v) { Length l = {v, LENGTH_VW}; return l; }
static inline Length length_vh(float v) { Length l = {v, LENGTH_VH}; return l; }
static inline Length length_cm(float v) { Length l = {v, LENGTH_CM}; return l; }

static inline float length_to_pixels(Length l, float parent_size,
                                     float viewport_w, float viewport_h, float dpi)
{
    switch (l.unit) {
    case LENGTH_PX: return l.value;
    case LENGTH_PERCENT: return parent_size * l.value / 100.0f;
    case LENGTH_VW: return viewport_w * l.value / 100.0f;
    case LENGTH_VH: return viewport_h * l.value / 100.0f;
    case LENGTH_CM: return l.value * dpi / 2.54f;
    }
    return l.value;
}

static inline float length_resolve(Length l, float parent_size,
                                   float viewport_w, float viewport_h)
{
    return length_to_pixels(l, parent_size, viewport_w, viewport_h,
                            WOLFSTORM_DEFAULT_DPI);
}

static inline const char *length_unit_str(Length l)
{
    switch (l.unit) {
    case LENGTH_PX: return "px";
    case LENGTH_PERCENT: return "%";
    case LENGTH_VW: return "vw";
    case LENGTH_VH: return "vh";
    case LENGTH_CM: return "cm";
    }
    return "vw";
}

typedef struct {
    const char *type;
    const char *text;
    const char *name;
    const char *css_class;
    const char *style;
    const char *title;
    const char *lang;
    const char *dir;
    const char *hidden;
    const char *tabindex;
    const char *accesskey;
    const char *contenteditable;
    const char *draggable;
    const char *spellcheck;
    const char *translate;
    const char *inert;
    const char *inputmode;
    const char *enterkeyhint;
    const char *popover;
    const char *slot;
    const char *part;
    const char *slime_element;
    const char *value;
    const char *placeholder;
    const char *readonly;
    const char *checked;
    const char *multiple;
    const char *min;
    const char *max;
    const char *step;
    const char *minlength;
    const char *maxlength;
    const char *pattern;
    const char *accept;
    const char *capture;
    const char *list;
    const char *size;
    const char *form;
    const char *dirname;
    const char *href;
    const char *target;
    const char *rel;
    const char *download;
    const char *hreflang;
    const char *referrerpolicy;
    const char *src;
    const char *alt;
    const char *width;
    const char *height;
    const char *loading;
    const char *decoding;
    const char *fetchpriority;
    const char *crossorigin;
    const char *usemap;
    const char *ismap;
    const char *srcset;
    const char *sizes;
    const char *controls;
    const char *preload;
    const char *poster;
    const char *colspan;
    const char *rowspan;
    const char *scope;
    const char *headers;
    const char *role;
    const char *aria_attrs;
    const char *data_attrs;
} HtmlAttributes;

typedef struct {
    const char *display;
    const char *position;
    const char *top;
    const char *right;
    const char *bottom;
    const char *left;
    const char *width;
    const char *height;
    const char *min_width;
    const char *min_height;
    const char *max_width;
    const char *max_height;
    const char *margin;
    const char *margin_top;
    const char *margin_right;
    const char *margin_bottom;
    const char *margin_left;
    const char *padding;
    const char *padding_top;
    const char *padding_right;
    const char *padding_bottom;
    const char *padding_left;
    const char *gap;
    const char *row_gap;
    const char *column_gap;
    const char *flex_direction;
    const char *flex_wrap;
    const char *flex_grow;
    const char *flex_shrink;
    const char *flex_basis;
    const char *flex;
    const char *order;
    const char *justify_content;
    const char *align_items;
    const char *align_content;
    const char *align_self;
    const char *justify_items;
    const char *justify_self;
    const char *place_items;
    const char *place_content;
    const char *place_self;
    const char *grid_template_columns;
    const char *grid_template_rows;
    const char *grid_template_areas;
    const char *grid_column;
    const char *grid_row;
    const char *grid_area;
    const char *grid_auto_flow;
    const char *grid_auto_columns;
    const char *grid_auto_rows;
    const char *background;
    const char *background_color;
    const char *background_image;
    const char *background_size;
    const char *background_position;
    const char *background_repeat;
    const char *background_attachment;
    const char *background_clip;
    const char *background_origin;
    const char *color;
    const char *opacity;
    const char *visibility;
    const char *overflow;
    const char *overflow_x;
    const char *overflow_y;
    const char *border;
    const char *border_width;
    const char *border_style;
    const char *border_color;
    const char *border_top;
    const char *border_right;
    const char *border_bottom;
    const char *border_left;
    const char *border_radius;
    const char *border_top_left_radius;
    const char *border_top_right_radius;
    const char *border_bottom_right_radius;
    const char *border_bottom_left_radius;
    const char *outline;
    const char *outline_width;
    const char *outline_style;
    const char *outline_color;
    const char *outline_offset;
    const char *box_shadow;
    const char *box_sizing;
    const char *font_family;
    const char *font_size;
    const char *font_weight;
    const char *font_style;
    const char *font_variant;
    const char *line_height;
    const char *letter_spacing;
    const char *word_spacing;
    const char *text_align;
    const char *text_decoration;
    const char *text_transform;
    const char *text_indent;
    const char *text_shadow;
    const char *text_overflow;
    const char *white_space;
    const char *word_break;
    const char *word_wrap;
    const char *overflow_wrap;
    const char *vertical_align;
    const char *direction;
    const char *unicode_bidi;
    const char *writing_mode;
    const char *list_style;
    const char *list_style_type;
    const char *list_style_position;
    const char *list_style_image;
    const char *cursor;
    const char *pointer_events;
    const char *user_select;
    const char *resize;
    const char *scroll_behavior;
    const char *scroll_snap_type;
    const char *scroll_snap_align;
    const char *overscroll_behavior;
    const char *touch_action;
    const char *transform;
    const char *transform_origin;
    const char *transform_style;
    const char *perspective;
    const char *perspective_origin;
    const char *backface_visibility;
    const char *translate;
    const char *rotate;
    const char *scale;
    const char *transition;
    const char *transition_property;
    const char *transition_duration;
    const char *transition_timing_function;
    const char *transition_delay;
    const char *animation;
    const char *animation_name;
    const char *animation_duration;
    const char *animation_timing_function;
    const char *animation_delay;
    const char *animation_iteration_count;
    const char *animation_direction;
    const char *animation_fill_mode;
    const char *animation_play_state;
    const char *filter;
    const char *backdrop_filter;
    const char *mix_blend_mode;
    const char *isolation;
    const char *clip_path;
    const char *mask;
    const char *mask_image;
    const char *object_fit;
    const char *object_position;
    const char *aspect_ratio;
    const char *container_type;
    const char *container_name;
    const char *container_query;
    const char *media_query;
    const char *supports_query;
    const char *content;
    const char *quotes;
    const char *counter_reset;
    const char *counter_increment;
    const char *accent_color;
    const char *caret_color;
    const char *color_scheme;
    const char *forced_color_adjust;
    const char *print_color_adjust;
    const char *scrollbar_width;
    const char *scrollbar_color;
    const char *scrollbar_gutter;
    const char *line_clamp;
    const char *tab_size;
    const char *hyphens;
    const char *text_wrap;
    const char *text_balance;
    const char *inset;
    const char *inset_block;
    const char *inset_inline;
    const char *margin_block;
    const char *margin_inline;
    const char *padding_block;
    const char *padding_inline;
    const char *block_size;
    const char *inline_size;
    const char *min_block_size;
    const char *min_inline_size;
    const char *max_block_size;
    const char *max_inline_size;
    const char *column_width;
    const char *columns;
    const char *column_rule;
    const char *column_span;
    const char *column_fill;
    const char *break_before;
    const char *break_after;
    const char *break_inside;
    const char *page_break_before;
    const char *page_break_after;
    const char *page_break_inside;
    const char *widows;
    const char *orphans;
    const char *image_rendering;
    const char *shape_outside;
    const char *css_float; /* "float" e palavra reservada em C */
    const char *clear;
    const char *table_layout;
    const char *border_collapse;
    const char *border_spacing;
    const char *caption_side;
    const char *empty_cells;
    int z_index;
    int webkit_line_clamp;
    bool user_select_enabled;
    int column_count;
} StyleAttributes;

typedef struct {
    const char *onclick;
    const char *ondblclick;
    const char *onmousedown;
    const char *onmouseup;
    const char *onmousemove;
    const char *onmouseover;
    const char *onmouseout;
    const char *onmouseenter;
    const char *onmouseleave;
    const char *oncontextmenu;
    const char *onwheel;
    const char *onkeydown;
    const char *onkeyup;
    const char *onkeypress;
    const char *onfocus;
    const char *onblur;
    const char *onfocusin;
    const char *onfocusout;
    const char *onchange;
    const char *oninput;
    const char *onsubmit;
    const char *onreset;
    const char *onselect;
    const char *oninvalid;
    const char *onload;
    const char *onerror;
    const char *onscroll;
    const char *onresize;
    const char *ondrag;
    const char *ondragstart;
    const char *ondragend;
    const char *ondragover;
    const char *ondragenter;
    const char *ondragleave;
    const char *ondrop;
    const char *ontouchstart;
    const char *ontouchmove;
    const char *ontouchend;
    const char *ontouchcancel;
    const char *onpointerdown;
    const char *onpointerup;
    const char *onpointermove;
    const char *onpointerover;
    const char *onpointerout;
    const char *onpointerenter;
    const char *onpointerleave;
    const char *onpointercancel;
    const char *ongotpointercapture;
    const char *onlostpointercapture;
    const char *onanimationstart;
    const char *onanimationend;
    const char *onanimationiteration;
    const char *onanimationcancel;
    const char *ontransitionstart;
    const char *ontransitionend;
    const char *ontransitionrun;
    const char *ontransitioncancel;
    const char *oncopy;
    const char *oncut;
    const char *onpaste;
    const char *onbeforecopy;
    const char *onbeforecut;
    const char *onbeforepaste;
    const char *onsearch;
    const char *ontoggle;
    const char *onclose;
    const char *oncancel;
    const char *onplay;
    const char *onpause;
    const char *onended;
    const char *ontimeupdate;
    const char *onvolumechange;
    const char *onseeking;
    const char *onseeked;
    const char *onwaiting;
    const char *oncanplay;
    const char *oncanplaythrough;
    const char *onloadeddata;
    const char *onloadedmetadata;
    const char *onloadstart;
    const char *onprogress;
    const char *onratechange;
    const char *onstalled;
    const char *onsuspend;
    const char *ondurationchange;
    const char *onemptied;
    const char *onabort;
    const char *onbeforeunload;
    const char *onunload;
    const char *onhashchange;
    const char *onpopstate;
    const char *onpageshow;
    const char *onpagehide;
    const char *ononline;
    const char *onoffline;
    const char *onmessage;
    const char *onstorage;
    const char *onvisibilitychange;
    const char *onfullscreenchange;
    const char *onfullscreenerror;
    const char *onbeforeprint;
    const char *onafterprint;
    const char *ondeviceorientation;
    const char *ondevicemotion;
    const char *ongamepadconnected;
    const char *ongamepaddisconnected;
    const char *onlanguagechange;
    const char *onunhandledrejection;
    const char *onsecuritypolicyviolation;
    const char *onslotchange;
    const char *onformdata;
    const char *onbeforematch;
    const char *oncontentvisibilityautostatechange;
    const char *oncontextlost;
    const char *oncontextrestored;
    const char *onwebglcontextcreationerror;
    const char *onpointerrawupdate;
    const char *onbeforexrselect;
    const char *onresizeobserver;
    const char *onintersection;
    const char *onmutation;
    const char *oncustom;
    const char *oncustom1;
    const char *oncustom2;
    const char *oncustom3;
    const char *oncustom4;
    const char *oncustom5;
    const char *oncustom6;
    const char *oncustom7;
    const char *oncustom8;
    const char *oncustom9;
    const char *oncustom10;
} ScriptAttributes;

typedef enum { DOCK_NONE, DOCK_TOP, DOCK_BOTTOM, DOCK_LEFT, DOCK_RIGHT,
               DOCK_CENTER, DOCK_HEAD, DOCK_FOOT, DOCK_SPECIAL } DockRegion;
typedef enum { DOCK_HORIZONTAL, DOCK_VERTICAL } DockOrientation;

typedef struct {
    DockRegion region;
    DockOrientation orientation;
    const char *dock_id, *dock_group;
    int dock_index;
    float dock_size, dock_min_size, dock_max_size;
    bool dock_collapsed, dock_pinned, dock_floating;
    const char *dock_tab, *dock_title, *dock_icon;
    bool dock_closable, dock_draggable, dock_resizable;
    float dock_split_ratio;
    const char *dock_split_direction, *dock_parent, *dock_children;
} DockAttributes;

typedef enum { MOBILE_PORTRAIT, MOBILE_LANDSCAPE } MobileOrientation;

typedef struct {
    MobileOrientation orientation;
    float viewport_width, viewport_height, device_pixel_ratio;
    float safe_area_top, safe_area_right, safe_area_bottom, safe_area_left;
    bool notch, foldable, touch_enabled, haptic_feedback;
    const char *status_bar_style, *navigation_bar_style;
    float keyboard_height;
    bool keyboard_visible;
    const char *breakpoint;
    bool is_mobile, is_tablet, is_desktop;
} MobileAttributes;

#endif /* WOLFSTORM_ATTRIBUTES_2D_H */
