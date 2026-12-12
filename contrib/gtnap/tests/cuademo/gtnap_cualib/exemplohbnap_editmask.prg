//
// Important!!
// HBNAP uses UTF-8. Save file in UTF8 format
//

#INCLUDE "hbnap.ch"

// Field definition (columns of V_FIELDS)
#DEFINE FLD_CELL     1   // Cell name of the Edit/Combo. Its error icon is cell + "_icon"
#DEFINE FLD_LABEL    2   // Field name in the global error list
#DEFINE FLD_VALID    3   // {|C_TEXT| C_ERROR} --> "" if the value is correct

********************************
PROC TST_FORM_EDITMASK(O_PARENT_FORM)
********************************

// No HBNAP_FORMS_CLOSE_ON_RETURN: [RETURN] would close the form bypassing the validation
LOCAL O_FORM := HBNAP_FORMS_LOAD(DIRET_FORMS() + "EditMask.nfm", DIRET_FORMS(), HBNAP_FORMS_CLOSE_ON_ESC)

LOCAL V_UF := { ;
    "AC", "AL", "AP", "AM", "BA", "CE", "DF", "ES", "GO", ;
    "MA", "MT", "MS", "MG", "PA", "PB", "PR", "PE", "PI", ;
    "RJ", "RN", "RS", "RO", "RR", "SC", "SP", "SE", "TO" ;
}

// The same validation functions are used by OnChange and by the global validation
LOCAL V_FIELDS := { ;
    { "name",   "Nome",            {|C| VALIDA_NOME(C) } }, ;
    { "email",  "E-mail",          {|C| VALIDA_EMAIL(C) } }, ;
    { "cpf",    "CPF",             {|C| VALIDA_CPF(C) } }, ;
    { "birth",  "Data nascimento", {|C| VALIDA_DATA(C) } }, ;
    { "reg",    "Data cadastro",   {|C| VALIDA_DATA(C) } }, ;
    { "cep",    "CEP",             {|C| VALIDA_CEP(C) } }, ;
    { "uf",     "UF",              {|C| VALIDA_UF(C, V_UF) } }, ;
    { "phone",  "Telefone",        {|C| VALIDA_TELEFONE(C) } }, ;
    { "amount", "Valor",           {|C| VALIDA_VALOR(C) } }, ;
    { "code",   "Código",          {|C| VALIDA_CODIGO(C) } } ;
}

LOCAL N_I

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
HBNAP_FORMS_SET_TEXT(O_FORM, "email", "amanda.callister@exemplo.com.br")
HBNAP_FORMS_SET_TEXT(O_FORM, "cpf", "123.456.789-09")
HBNAP_FORMS_SET_TEXT(O_FORM, "birth", "15/03/1985")
HBNAP_FORMS_SET_TEXT(O_FORM, "reg", "02/11/2024")
HBNAP_FORMS_SET_TEXT(O_FORM, "cep", "60160-230")
HBNAP_FORMS_SET_TEXT(O_FORM, "uf", "CE")
HBNAP_FORMS_SET_TEXT(O_FORM, "phone", "(85) 98765-4321")
HBNAP_FORMS_SET_TEXT(O_FORM, "amount", "1234,50")
HBNAP_FORMS_SET_TEXT(O_FORM, "code", "AB12CD")

// OnChange: validate the field and show/hide its error icon. Never keeps the focus
FOR N_I := 1 TO Len(V_FIELDS)
    HBNAP_FORMS_ONCHANGE(O_FORM, V_FIELDS[N_I][FLD_CELL], ONCHANGE_BLOCK(O_FORM, V_FIELDS[N_I]))
NEXT

// Initial state of error icons (OnChange is not launched by HBNAP_FORMS_SET_TEXT)
VALIDA_FORM(O_FORM, V_FIELDS)

// Save: global validation. The form is closed only if all fields are correct
HBNAP_FORMS_ONCLICK(O_FORM, "salvar_button", {|| SALVAR(O_FORM, V_FIELDS) })
HBNAP_FORMS_ONCLICK(O_FORM, "salvar_tool", {|| SALVAR(O_FORM, V_FIELDS) })

// Cut: clear all fields
HBNAP_FORMS_ONCLICK(O_FORM, "cortar_tool", {|| LIMPAR(O_FORM, V_FIELDS) })

HBNAP_FORMS_MODAL(O_FORM, O_PARENT_FORM)
HBNAP_FORMS_DESTROY(O_FORM)
RETURN

********************************
// Must be a separate function: a codeblock created inside the FOR loop
// would share the loop variable (all blocks would see the last field)
STAT FUNC ONCHANGE_BLOCK(O_FORM, V_FIELD)
********************************
// Returns NIL --> The control never keeps the focus (.F. would act as Clipper VALID)
RETURN {|C_TEXT| VALIDA_CAMPO(O_FORM, V_FIELD, C_TEXT), NIL }

********************************
// Validates a field value and updates its error icon. Returns the error message ("" if correct)
STAT FUNC VALIDA_CAMPO(O_FORM, V_FIELD, C_TEXT)
********************************
LOCAL C_ERROR := Eval(V_FIELD[FLD_VALID], AllTrim(C_TEXT))
LOCAL C_ICON := V_FIELD[FLD_CELL] + "_icon"

IF Empty(C_ERROR)
    HBNAP_FORMS_VISIBLE(O_FORM, C_ICON, .F.)
ELSE
    HBNAP_FORMS_TOOLTIP(O_FORM, C_ICON, C_ERROR)
    HBNAP_FORMS_VISIBLE(O_FORM, C_ICON, .T.)
ENDIF
RETURN C_ERROR

********************************
// Validates all fields. Returns the list of errors (empty if the form is correct)
STAT FUNC VALIDA_FORM(O_FORM, V_FIELDS)
********************************
LOCAL V_ERRORS := {}
LOCAL N_I, C_ERROR

FOR N_I := 1 TO Len(V_FIELDS)
    C_ERROR := VALIDA_CAMPO(O_FORM, V_FIELDS[N_I], HBNAP_FORMS_GET_TEXT(O_FORM, V_FIELDS[N_I][FLD_CELL]))
    IF !Empty(C_ERROR)
        AAdd(V_ERRORS, V_FIELDS[N_I][FLD_LABEL] + ": " + C_ERROR)
    ENDIF
NEXT
RETURN V_ERRORS

********************************
STAT FUNC SALVAR(O_FORM, V_FIELDS)
********************************
LOCAL V_ERRORS := VALIDA_FORM(O_FORM, V_FIELDS)
LOCAL C_TEXT, N_I

IF Empty(V_ERRORS)
    HBNAP_FORMS_STOP_MODAL(O_FORM, 1)
ELSE
    C_TEXT := "Corrija os seguintes campos:" + hb_eol()
    FOR N_I := 1 TO Len(V_ERRORS)
        C_TEXT += hb_eol() + "- " + V_ERRORS[N_I]
    NEXT
    INFO_MESSAGE_BOX(C_TEXT, O_FORM)
ENDIF
RETURN NIL

********************************
// Clears all fields and hides the error icons
// (an empty form is not validated until the user edits or saves)
STAT FUNC LIMPAR(O_FORM, V_FIELDS)
********************************
LOCAL N_I

FOR N_I := 1 TO Len(V_FIELDS)
    HBNAP_FORMS_SET_TEXT(O_FORM, V_FIELDS[N_I][FLD_CELL], "")
    HBNAP_FORMS_VISIBLE(O_FORM, V_FIELDS[N_I][FLD_CELL] + "_icon", .F.)
NEXT
RETURN NIL

********************************
// Utility: only the digits of a text (removes mask literals and '_' placeholders)
STAT FUNC SO_DIGITOS(C_TEXT)
********************************
LOCAL C_RES := ""
LOCAL N_I, C_CHAR

FOR N_I := 1 TO Len(C_TEXT)
    C_CHAR := SubStr(C_TEXT, N_I, 1)
    IF IsDigit(C_CHAR)
        C_RES += C_CHAR
    ENDIF
NEXT
RETURN C_RES

//
// Field validators. Receive the field text and return the error message ("" if correct)
// They don't depend on the form, so they can be reused in other forms
//

********************************
STAT FUNC VALIDA_NOME(C_TEXT)
********************************
// Text in UTF-8: hb_UTF8Len() counts characters, Len() counts bytes
IF hb_UTF8Len(C_TEXT) < 3
    RETURN "O nome deve ter pelo menos 3 caracteres"
ENDIF
RETURN ""

********************************
STAT FUNC VALIDA_EMAIL(C_TEXT)
********************************
IF Empty(C_TEXT)
    RETURN "Informe o e-mail"
ENDIF
IF !hb_RegExLike("[A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)*\.[A-Za-z]{2,}", C_TEXT)
    RETURN "E-mail inválido"
ENDIF
RETURN ""

********************************
STAT FUNC VALIDA_CPF(C_TEXT)
********************************
LOCAL C_CPF := SO_DIGITOS(C_TEXT)
LOCAL N_SUM, N_DV, N_I, N_J

IF Len(C_CPF) != 11
    RETURN "O CPF deve ter 11 dígitos"
ENDIF

// 000.000.000-00, 111.111.111-11, ... pass the check digit test, but are not valid
IF C_CPF == Replicate(Left(C_CPF, 1), 11)
    RETURN "CPF inválido"
ENDIF

// Two check digits (modulo 11)
FOR N_J := 9 TO 10
    N_SUM := 0
    FOR N_I := 1 TO N_J
        N_SUM += Val(SubStr(C_CPF, N_I, 1)) * (N_J + 2 - N_I)
    NEXT
    N_DV := (N_SUM * 10) % 11
    IF N_DV == 10
        N_DV := 0
    ENDIF
    IF N_DV != Val(SubStr(C_CPF, N_J + 1, 1))
        RETURN "Dígito verificador do CPF inválido"
    ENDIF
NEXT
RETURN ""

********************************
STAT FUNC VALIDA_DATA(C_TEXT)
********************************
LOCAL D_DATE

IF Len(SO_DIGITOS(C_TEXT)) != 8
    RETURN "Data incompleta (dd/mm/aaaa)"
ENDIF

// Empty date if the day/month doesn't exist (31/02/2024)
D_DATE := hb_CToD(C_TEXT, "dd/mm/yyyy")
IF Empty(D_DATE)
    RETURN "Data inexistente"
ENDIF
IF D_DATE > Date()
    RETURN "A data não pode ser futura"
ENDIF
RETURN ""

********************************
STAT FUNC VALIDA_CEP(C_TEXT)
********************************
IF Len(SO_DIGITOS(C_TEXT)) != 8
    RETURN "O CEP deve ter 8 dígitos"
ENDIF
RETURN ""

********************************
STAT FUNC VALIDA_UF(C_TEXT, V_UF)
********************************
IF AScan(V_UF, {|C| C == Upper(C_TEXT) }) == 0
    RETURN "UF inexistente"
ENDIF
RETURN ""

********************************
STAT FUNC VALIDA_TELEFONE(C_TEXT)
********************************
LOCAL C_PHONE := SO_DIGITOS(C_TEXT)

// DDD + 8 digits (landline) or DDD + 9 digits (mobile)
IF Len(C_PHONE) != 10 .AND. Len(C_PHONE) != 11
    RETURN "Telefone incompleto"
ENDIF
IF Left(C_PHONE, 1) == "0"
    RETURN "DDD inválido"
ENDIF
IF Len(C_PHONE) == 11 .AND. SubStr(C_PHONE, 3, 1) != "9"
    RETURN "Celular deve começar por 9"
ENDIF
RETURN ""

********************************
STAT FUNC VALIDA_VALOR(C_TEXT)
********************************
// Numeric mask '@E': '.' thousands, ',' decimals --> "R$ 1.234,50"
LOCAL C_NUM := ""
LOCAL N_I, C_CHAR

FOR N_I := 1 TO Len(C_TEXT)
    C_CHAR := SubStr(C_TEXT, N_I, 1)
    IF IsDigit(C_CHAR) .OR. C_CHAR == "-"
        C_NUM += C_CHAR
    ELSEIF C_CHAR == ","
        C_NUM += "."
    ENDIF
NEXT

IF Val(C_NUM) <= 0
    RETURN "O valor deve ser maior que zero"
ENDIF
RETURN ""

********************************
STAT FUNC VALIDA_CODIGO(C_TEXT)
********************************
LOCAL C_CODE := StrTran(StrTran(C_TEXT, "_", ""), " ", "")

IF Len(C_CODE) != 6
    RETURN "O código deve ter 6 caracteres"
ENDIF
RETURN ""
