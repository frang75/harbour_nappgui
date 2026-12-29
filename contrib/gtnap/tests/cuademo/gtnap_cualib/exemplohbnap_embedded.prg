//
// Important!!
// HBNAP uses UTF-8. Save file in UTF8 format
//

#INCLUDE "hbnap.ch"

// Embedded_layouts.nfm:
//    toolbar -> Toolbar.nfm
//    shipping -> Address.nfm
//    billing -> Address.nfm
//
// Address.nfm is embedded twice. "name_edit" would be always the first one,
// so the edits are accessed by qualified names: "shipping.name_edit", "billing.name_edit"
STATIC V_FIELDS := { "name_edit", "address_edit", "city_edit", "country_edit", "cp_edit", "email_edit", "phone_edit" }

********************************
STAT FUNC ADDRESS_TEXT(C_TITLE, V_ADDRESS)
********************************
LOCAL C_TEXT := C_TITLE
LOCAL i

FOR i := 1 TO Len(V_FIELDS)
    C_TEXT += HB_EOL() + "    " + V_ADDRESS[i]
NEXT

RETURN C_TEXT

********************************
STAT PROC SAVE_ADDRESSES(O_FORM, V_SHIPPING, V_BILLING)
********************************
// Recovery data from form to vectors
HBNAP_FORMS_BIND_STORE(O_FORM)
INFO_MESSAGE_BOX(ADDRESS_TEXT("Shipping Address", V_SHIPPING) + HB_EOL() + ADDRESS_TEXT("Billing Address", V_BILLING), O_FORM)
RETURN

********************************
STAT PROC COPY_ADDRESS(O_FORM)
********************************
// Copy the shipping address into the billing one
LOCAL i

FOR i := 1 TO Len(V_FIELDS)
    HBNAP_FORMS_SET_TEXT(O_FORM, "billing." + V_FIELDS[i], HBNAP_FORMS_GET_TEXT(O_FORM, "shipping." + V_FIELDS[i]))
NEXT

RETURN

********************************
STAT PROC UNDO_ADDRESSES(O_FORM, V_SHIPPING, V_BILLING)
********************************
// Back to the last saved values
LOCAL i

FOR i := 1 TO Len(V_FIELDS)
    HBNAP_FORMS_SET_TEXT(O_FORM, "shipping." + V_FIELDS[i], V_SHIPPING[i])
    HBNAP_FORMS_SET_TEXT(O_FORM, "billing." + V_FIELDS[i], V_BILLING[i])
NEXT

RETURN

********************************
PROC TST_FORM_EMBEDDED(O_PARENT_FORM)
********************************
LOCAL C_ERROR := ""
LOCAL O_FORM := HBNAP_FORMS_LOAD(DIRET_FORMS() + "Embedded_layouts.nfm", DIRET_FORMS(), hb_bitOr(HBNAP_FORMS_RESIZABLE, HBNAP_FORMS_CLOSE_ON_ESC), @C_ERROR)
LOCAL V_SHIPPING := { "Maria Silva", "Av. Paulista, 1578", "São Paulo", "Brasil", "01310-200", "maria@example.com", "(11) 5555-0101" }
LOCAL V_BILLING := { "João Souza", "Rua da Bahia, 1148", "Belo Horizonte", "Brasil", "30160-011", "joao@example.com", "(31) 5555-0102" }
LOCAL V_BIND

// The form, or any of its embedded layouts, can't be read
IF Empty(O_FORM)
    INFO_MESSAGE_BOX("Embedded layouts demo" + HB_EOL() + C_ERROR, O_PARENT_FORM)
    RETURN
ENDIF

V_BIND := { ;
                {"shipping.name_edit", @V_SHIPPING[1] }, ;
                {"shipping.address_edit", @V_SHIPPING[2] }, ;
                {"shipping.city_edit", @V_SHIPPING[3] }, ;
                {"shipping.country_edit", @V_SHIPPING[4] }, ;
                {"shipping.cp_edit", @V_SHIPPING[5] }, ;
                {"shipping.email_edit", @V_SHIPPING[6] }, ;
                {"shipping.phone_edit", @V_SHIPPING[7] }, ;
                {"billing.name_edit", @V_BILLING[1] }, ;
                {"billing.address_edit", @V_BILLING[2] }, ;
                {"billing.city_edit", @V_BILLING[3] }, ;
                {"billing.country_edit", @V_BILLING[4] }, ;
                {"billing.cp_edit", @V_BILLING[5] }, ;
                {"billing.email_edit", @V_BILLING[6] }, ;
                {"billing.phone_edit", @V_BILLING[7] } ;
          }

HBNAP_FORMS_TITLE(O_FORM, "Embedded layouts demo")
HBNAP_FORMS_BIND(O_FORM, V_BIND)

// There is only one toolbar, so the simple names are enough
HBNAP_FORMS_TOOLTIP(O_FORM, "save_tool", "Salvar")
HBNAP_FORMS_TOOLTIP(O_FORM, "copy_tool", "Copiar o endereço de entrega para o de cobrança")
HBNAP_FORMS_TOOLTIP(O_FORM, "undo_tool", "Voltar aos últimos valores salvos")
HBNAP_FORMS_TOOLTIP(O_FORM, "exit_tool", "Sair")
HBNAP_FORMS_ONCLICK(O_FORM, "save_tool", {|| SAVE_ADDRESSES(O_FORM, V_SHIPPING, V_BILLING) })
HBNAP_FORMS_ONCLICK(O_FORM, "copy_tool", {|| COPY_ADDRESS(O_FORM) })
HBNAP_FORMS_ONCLICK(O_FORM, "undo_tool", {|| UNDO_ADDRESSES(O_FORM, V_SHIPPING, V_BILLING) })
HBNAP_FORMS_ONCLICK(O_FORM, "exit_tool", {|| HBNAP_FORMS_STOP_MODAL(O_FORM, 0) })

// The qualified name is also valid
HBNAP_FORMS_ONCLICK(O_FORM, "toolbar.help_tool", {|| INFO_MESSAGE_BOX("Toolbar.nfm e Address.nfm são layouts embutidos em Embedded_layouts.nfm", O_FORM) })

HBNAP_FORMS_MODAL(O_FORM, O_PARENT_FORM)
HBNAP_FORMS_DESTROY(O_FORM)
RETURN
