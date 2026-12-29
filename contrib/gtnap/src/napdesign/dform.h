/* Design form */

#include "designer.hxx"

DForm *dform_empty(Designer *app);

DForm *dform_read(Stream *stm, Designer *app, fferror_t *error);

DForm *dform_copy(const DForm *form);

void dform_destroy(DForm **form);

void dform_write(Stream *stm, DForm *form);

void dform_compose(DForm *form);

bool_t dform_update_embeds(DForm *form);

void dform_description(DForm *form, const char_t *desc);

const char_t* dform_get_description(const DForm *form);

void dform_embed_paths(const DForm *form, ArrPt(String) *paths);

void dform_embed_rename(DForm *form, const char_t *path, const char_t *new_path);

void dform_set(DForm *form, Panel *inspect, Panel *propedit);

bool_t dform_need_save(const DForm *form);

bool_t dform_can_undo(const DForm *form);

bool_t dform_can_redo(const DForm *form);

bool_t dform_OnMove(DForm *form, const real32_t mouse_x, const real32_t mouse_y);

bool_t dform_OnClick(DForm *form, Window *window, Panel *inspect, Panel *propedit, const Font *font, const widget_t widget, const real32_t mouse_x, const real32_t mouse_y, const gui_mouse_t button);

bool_t dform_OnExit(DForm *form);

bool_t dform_OnCursorNav(DForm *form, const vkey_t key, Panel *inspect, Panel *propedit);

bool_t dform_OnSupr(DForm *form, Panel *inspect, Panel *propedit);

bool_t dform_OnCopy(DForm *form, DClipBoard *clipboard);

bool_t dform_OnPaste(DForm *form, const DClipBoard *clipboard, Panel *inspect, Panel *propedit);

bool_t dform_OnUndo(DForm *form, Panel *inspect, Panel *propedit);

bool_t dform_OnRedo(DForm *form, Panel *inspect, Panel *propedit);

bool_t dform_OnChangeEmbed(DForm *form, Window *window, Panel *inspect, Panel *propedit, const Font *font, const DSelect *sel);

bool_t dform_OnPromoteLeft(DForm *form, const DSelect *sel, Panel *inspect, Panel *propedit);

bool_t dform_OnPromoteRight(DForm *form, const DSelect *sel, Panel *inspect, Panel *propedit);

bool_t dform_OnPromoteTop(DForm *form, const DSelect *sel, Panel *inspect, Panel *propedit);

bool_t dform_OnPromoteBottom(DForm *form, const DSelect *sel, Panel *inspect, Panel *propedit);

bool_t dform_OnPromoteCell(DForm *form, const DSelect *sel, Panel *inspect, Panel *propedit);

bool_t dform_can_reduce(const DSelect *sel);

bool_t dform_OnReduceLayout(DForm *form, const DSelect *sel, Panel *inspect, Panel *propedit);

V2Df dform_get_origin(const DForm *form);

DSelect dform_get_sel(const DForm *form);

void dform_origin(DForm *form, const V2Df origin);

void dform_insert_col(DForm *form, Panel *inspect, const DSelect *sel, const uint32_t col_id);

void dform_insert_row(DForm *form, Panel *inspect, const DSelect *sel, const uint32_t row_id);

void dform_remove_col(DForm *form, Panel *inspect, const DSelect *sel, const uint32_t col_id);

void dform_remove_row(DForm *form, Panel *inspect, const DSelect *sel, const uint32_t row_id);

void dform_synchro_cell_image(DForm *form, const DSelect *sel, const Image *image, const char_t *imgname);

void dform_synchro_label(DForm *form, const DSelect *sel);

void dform_synchro_button(DForm *form, const DSelect *sel);

void dform_synchro_check(DForm *form, const DSelect *sel);

void dform_synchro_radio(DForm *form, const DSelect *sel);

void dform_synchro_tool(DForm *form, const DSelect *sel);

void dform_synchro_popup(DForm *form, const DSelect *sel, const char_t *resource_path);

void dform_synchro_edit(DForm *form, const DSelect *sel);

void dform_synchro_combo(DForm *form, const DSelect *sel);

void dform_synchro_tabs(DForm *form, const DSelect *sel, const char_t *resource_path);

void dform_synchro_listbox(DForm *form, const DSelect *sel, const char_t *resource_path);

void dform_synchro_slider(DForm *form, const DSelect *sel);

void dform_synchro_vslider(DForm *form, const DSelect *sel);

void dform_synchro_progress(DForm *form, const DSelect *sel);

void dform_synchro_view(DForm *form, const DSelect *sel);

void dform_synchro_sview(DForm *form, const DSelect *sel);

void dform_synchro_textview(DForm *form, const DSelect *sel);

void dform_synchro_imageview(DForm *form, const DSelect *sel);

void dform_synchro_table(DForm *form, const DSelect *sel);

void dform_synchro_date(DForm *form, const DSelect *sel);

void dform_synchro_panel(DForm *form, const DSelect *sel);

void dform_synchro_hline(DForm *form, const DSelect *sel);

void dform_synchro_vline(DForm *form, const DSelect *sel);

void dform_synchro_layout(DForm *form, const DSelect *sel);

void dform_synchro_col(DForm *form, const DSelect *sel, const FColumn *fcol, const uint32_t col);

void dform_synchro_row(DForm *form, const DSelect *sel, const FRow *frow, const uint32_t row);

void dform_synchro_cols_expand(DForm *form, const DSelect *sel);

void dform_synchro_rows_expand(DForm *form, const DSelect *sel);

void dform_synchro_cell(DForm *form, const DSelect *sel, const FCell *fcell, const uint32_t col, const uint32_t row);

FCell *dform_sel_fcell(const DSelect *sel);

void dform_draw(const DForm *form, const widget_t swidget, const Font *default_font, const Font *bold_font, const cmode_t cmode, const DColors *colors, const char_t *form_name, const bool_t focus, DCtx *ctx);

void dform_cell_name(const DForm *form, FCell *fcell, const char_t *name);

bool_t dform_cell_name_dup(const DForm *form, const FCell *fcell, String **path);

color_t dform_dup_color(void);

const char_t *dform_layout_name(const DForm *form, const FLayout *flayout);

uint32_t dform_selpath_size(const DForm *form);

const char_t *dform_cell_type(const celltype_t type);

const Image *dform_cell_icon(const celltype_t type);

const char_t *dform_selpath_caption(const DForm *form, const uint32_t col, const uint32_t row);

const Image *dform_selpath_icon(const DForm *form, const uint32_t col, const uint32_t row);

color_t dform_selpath_color(const DForm *form, const uint32_t col, const uint32_t row);

void dform_inspect_select(DForm *form, Panel *propedit, const uint32_t row);

void dform_set_need_save(DForm *form);

bool_t dform_is_changed(const DForm *form);

void dform_update_sel(DForm *form, const DSelect *sel);

void dform_simulate(DForm *form, const char_t *form_name, Window *window);

void dform_simulate_resizable(DForm *form, const char_t *form_name, Window *window);
