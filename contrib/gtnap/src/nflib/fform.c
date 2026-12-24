/* Form */

#include "fform.h"
#include "flayout.h"
#include "nflib.inl"
#include <core/dbind.h>
#include <core/heap.h>
#include <core/stream.h>
#include <core/strings.h>
#include <sewer/cassert.h>
#include <sewer/ptr.h>

/*---------------------------------------------------------------------------*/

static const uint16_t i_FORM_HEADER = 0xFE55;
static const uint16_t i_VERSION = 0;

/*---------------------------------------------------------------------------*/

FForm *fform_create(void)
{
    FForm *form = heap_new0(FForm);
    form->description = str_c("");
    form->layout = flayout_create(1, 1);
    return form;
}

/*---------------------------------------------------------------------------*/

FForm *fform_read(Stream *stm, fferror_t *error)
{
    FForm *form = heap_new0(FForm);
    fferror_t err = ekFFORM_OK;
    uint16_t header = stm_read_u16(stm);

    /* New form structure */
    if (header == i_FORM_HEADER)
    {
        uint16_t version = stm_read_u16(stm);
        if (version <= i_VERSION)
        {
            form->description = str_read(stm);
            if (stm_state(stm) == ekSTOK)
            {
                uint16_t lvers = stm_read_u16(stm);
                if (lvers <= flayout_version())
                    form->layout = flayout_read_with_vers(stm, lvers);
                else
                    err = ekFFORM_NEWER;
            }
        }
        else
        {
            err = ekFFORM_NEWER;
        }
    }
    /* Old version, just a FLayout.
       Current versions always write the form header, so a higher layout version is not a newer form */
    else if (header <= flayout_version())
    {
        form->description = str_c("");
        form->layout = flayout_read_with_vers(stm, header);
    }

    if (err == ekFFORM_OK && (form->layout == NULL || stm_state(stm) != ekSTOK))
        err = ekFFORM_CORRUPT;

    if (err != ekFFORM_OK)
    {
        if (form->description != NULL)
            str_destroy(&form->description);
        if (form->layout != NULL)
            flayout_destroy(&form->layout);
        heap_delete(&form, FForm);
    }

    ptr_assign(error, err);
    return form;
}

/*---------------------------------------------------------------------------*/

void fform_destroy(FForm **form)
{
    cassert_no_null(form);
    cassert_no_null(*form);
    str_destroy(&(*form)->description);
    flayout_destroy(&(*form)->layout);
    heap_delete(form, FForm);
    /* TODO: Change by */
    /* dbind_destroy(layout, FLayout); */
}

/*---------------------------------------------------------------------------*/

void fform_write(Stream *stm, const FForm *form)
{
    cassert_no_null(form);
    stm_write_u16(stm, i_FORM_HEADER);
    stm_write_u16(stm, i_VERSION);
    str_write(stm, form->description);
    flayout_write(stm, form->layout);
}

