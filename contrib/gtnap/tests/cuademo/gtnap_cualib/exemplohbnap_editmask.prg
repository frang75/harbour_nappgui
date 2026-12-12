//
// Important!!
// HBNAP uses UTF-8. Save file in UTF8 format
//

#INCLUDE "hbnap.ch"

********************************
PROC TST_FORM_EDITMASK(O_PARENT_FORM)
********************************

LOCAL O_FORM := HBNAP_FORMS_LOAD(DIRET_FORMS() + "EditMask.nfm", DIRET_FORMS(), hb_bitOr(HBNAP_FORMS_CLOSE_ON_ESC, HBNAP_FORMS_CLOSE_ON_RETURN))

LOCAL V_UF := { ;
    "AC", "AL", "AP", "AM", "BA", "CE", "DF", "ES", "GO", ;
    "MA", "MT", "MS", "MG", "PA", "PB", "PR", "PE", "PI", ;
    "RJ", "RN", "RS", "RO", "RR", "SC", "SP", "SE", "TO" ;
}

HBNAP_FORMS_TITLE(O_FORM, "Máscaras de edição (PICTURE)")

// Positional masks (PICTURE). Empty positions are shown with '_'
HBNAP_FORMS_EDIT_MASK(O_FORM, "cpf", "999.999.999-99", HBNAP_MASK_PICTURE)
HBNAP_FORMS_EDIT_MASK(O_FORM, "birth", "99/99/9999", HBNAP_MASK_PICTURE)
HBNAP_FORMS_EDIT_MASK(O_FORM, "reg", "99/99/9999", HBNAP_MASK_PICTURE)
HBNAP_FORMS_EDIT_MASK(O_FORM, "cep", "99999-999", HBNAP_MASK_PICTURE)
HBNAP_FORMS_EDIT_MASK(O_FORM, "phone", "(99) 99999-9999", HBNAP_MASK_PICTURE)
HBNAP_FORMS_EDIT_MASK(O_FORM, "code", "@! NNNNNN", HBNAP_MASK_PICTURE)

// ComboBox also supports masks (only the edit part)
HBNAP_FORMS_ITEM_LIST(O_FORM, "uf", V_UF)
HBNAP_FORMS_EDIT_MASK(O_FORM, "uf", "@! AA", HBNAP_MASK_PICTURE)

// Numeric mask. '$' is a fill character in numeric masks, so it must be escaped
HBNAP_FORMS_EDIT_MASK(O_FORM, "amount", "@E R\$ 999,999,999.99", HBNAP_MASK_NUMBER)

// Initial values. Text is fitted into the mask
HBNAP_FORMS_SET_TEXT(O_FORM, "name", "Amanda Callister")
HBNAP_FORMS_SET_TEXT(O_FORM, "cpf", "123.456.789-09")
HBNAP_FORMS_SET_TEXT(O_FORM, "birth", "15/03/1985")
HBNAP_FORMS_SET_TEXT(O_FORM, "reg", "02/11/2024")
HBNAP_FORMS_SET_TEXT(O_FORM, "cep", "60160-230")
HBNAP_FORMS_SET_TEXT(O_FORM, "uf", "CE")
HBNAP_FORMS_SET_TEXT(O_FORM, "phone", "(85) 98765-4321")
HBNAP_FORMS_SET_TEXT(O_FORM, "amount", "1234,50")
HBNAP_FORMS_SET_TEXT(O_FORM, "code", "AB12CD")

HBNAP_FORMS_ONCLICK(O_FORM, "ok_button", {|| HBNAP_FORMS_STOP_MODAL(O_FORM, 1) })
HBNAP_FORMS_ONCLICK(O_FORM, "cancel_button", {|| HBNAP_FORMS_STOP_MODAL(O_FORM, 0) })

HBNAP_FORMS_MODAL(O_FORM, O_PARENT_FORM)
HBNAP_FORMS_DESTROY(O_FORM)
RETURN
