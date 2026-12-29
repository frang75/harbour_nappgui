/* Property editor */

#include "designer.hxx"

Panel *propedit_create(Designer *app, Panel *inspect);

void propedit_set(Panel *panel, DForm *form, const DSelect *cellsel, const DSelect *laysel, const bool_t locked);
