/* Embedded layouts read from disk */

#include "fembeds.h"
#include "fform.h"
#include <core/arrst.h>
#include <core/heap.h>
#include <core/stream.h>
#include <core/strings.h>
#include <sewer/cassert.h>
#include <sewer/ptr.h>

typedef struct _embeditem_t EmbedItem;

struct _embeditem_t
{
    String *path;
    FForm *form;
    bool_t loading;
    bool_t cyclic;
};

struct _fembeds_t
{
    ArrSt(EmbedItem) *items;
};

DeclSt(EmbedItem);

/*---------------------------------------------------------------------------*/

static void i_remove_item(EmbedItem *item)
{
    cassert_no_null(item);
    str_destroy(&item->path);
    if (item->form != NULL)
        fform_destroy(&item->form);
}

/*---------------------------------------------------------------------------*/

static uint32_t i_find_item(const FEmbeds *embeds, const char_t *path)
{
    cassert_no_null(embeds);
    arrst_foreach_const(item, embeds->items, EmbedItem)
        if (str_equ(item->path, path) == TRUE)
            return item_i;
    arrst_end()
    return UINT32_MAX;
}

/*---------------------------------------------------------------------------*/

static void i_set_error(String **error, const char_t *chain, const char_t *msg)
{
    if (error != NULL && *error == NULL)
        *error = str_printf("%s: %s", chain, msg);
}

/*---------------------------------------------------------------------------*/

static FForm *i_read_form(const char_t *embed_path, const char_t *path, const char_t *chain, String **error)
{
    FForm *form = NULL;
    ferror_t ferr = ekFOK;
    Stream *stm = NULL;
    String *pathname = NULL;

    if (str_empty_c(embed_path) == TRUE)
        pathname = str_cpath("%s.nfm", path);
    else
        pathname = str_cpath("%s/%s.nfm", embed_path, path);

    stm = stm_from_file(tc(pathname), &ferr);

    if (stm != NULL)
    {
        fferror_t err = ekFFORM_OK;
        form = fform_read(stm, &err);
        if (err == ekFFORM_NEWER)
            i_set_error(error, chain, "created with a newer version");
        else if (err != ekFFORM_OK)
            i_set_error(error, chain, "corrupt file");
        stm_close(&stm);
    }
    else if (ferr == ekFNOPATH || ferr == ekFNOFILE)
    {
        i_set_error(error, chain, "file not found");
    }
    else
    {
        i_set_error(error, chain, "file can't be opened");
    }

    str_destroy(&pathname);
    return form;
}

/*---------------------------------------------------------------------------*/

static void i_read_layout(FEmbeds *embeds, const FLayout *layout, const uint32_t owner, const char_t *chain, const char_t *embed_path, String **error)
{
    cassert_no_null(embeds);
    cassert_no_null(layout);
    arrst_foreach_const(cell, layout->cells, FCell)
        if (cell->type == ekCELL_TYPE_LAYOUT)
        {
            i_read_layout(embeds, cell->widget.layout, owner, chain, embed_path, error);
        }
        else if (cell->type == ekCELL_TYPE_EMBED)
        {
            const char_t *path = tc(cell->widget.embed->path);
            uint32_t id = i_find_item(embeds, path);
            bool_t cyclic = FALSE;
            String *nchain = NULL;

            if (str_empty_c(chain) == TRUE)
                nchain = str_c(path);
            else
                nchain = str_printf("%s > %s", chain, path);

            if (id != UINT32_MAX)
                cyclic = arrst_get_const(embeds->items, id, EmbedItem)->loading;

            if (cyclic == TRUE)
            {
                i_set_error(error, tc(nchain), "cyclic reference");
                if (owner != UINT32_MAX)
                    arrst_get(embeds->items, owner, EmbedItem)->cyclic = TRUE;
            }
            else if (id == UINT32_MAX)
            {
                FForm *form = i_read_form(embed_path, path, tc(nchain), error);
                EmbedItem *item = arrst_new0(embeds->items, EmbedItem);
                item->path = str_c(path);
                item->form = form;
                item->loading = TRUE;
                id = arrst_size(embeds->items, EmbedItem) - 1;

                if (form != NULL)
                    i_read_layout(embeds, form->layout, id, tc(nchain), embed_path, error);

                /* Without the layouts that close a cycle, any traversal is finite */
                item = arrst_get(embeds->items, id, EmbedItem);
                item->loading = FALSE;
                if (item->cyclic == TRUE)
                    fform_destroy(&item->form);
            }

            str_destroy(&nchain);
        }
    arrst_end()
}

/*---------------------------------------------------------------------------*/

FEmbeds *fembeds_read(const FForm *form, const char_t *embed_path, String **error)
{
    FEmbeds *embeds = heap_new0(FEmbeds);
    cassert_no_null(form);
    ptr_assign(error, NULL);
    embeds->items = arrst_create(EmbedItem);
    i_read_layout(embeds, form->layout, UINT32_MAX, "", embed_path != NULL ? embed_path : "", error);
    return embeds;
}

/*---------------------------------------------------------------------------*/

void fembeds_destroy(FEmbeds **embeds)
{
    cassert_no_null(embeds);
    cassert_no_null(*embeds);
    arrst_destroy(&(*embeds)->items, i_remove_item, EmbedItem);
    heap_delete(embeds, FEmbeds);
}

/*---------------------------------------------------------------------------*/

const FLayout *fembeds_layout(const FEmbeds *embeds, const char_t *path)
{
    if (embeds != NULL)
    {
        uint32_t id = i_find_item(embeds, path);
        if (id != UINT32_MAX)
        {
            const EmbedItem *item = arrst_get_const(embeds->items, id, EmbedItem);
            if (item->form != NULL)
                return item->form->layout;
        }
    }

    return NULL;
}
