//
// Important!!
// HBNAP uses UTF-8. Save file in UTF8 format
//

#INCLUDE "hbnap.ch"
#INCLUDE "set.ch"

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
    { "amount", "Valor",           {|| VALIDA_VALOR(HBNAP_FORMS_GET_REAL(O_FORM, "amount")) } }, ;
    { "code",   "Código",          {|C| VALIDA_CODIGO(C) } } ;
}

// Harbour variables mapped to the form (HBNAP_FORMS_BIND). Each one with its own type
LOCAL C_NAME := "Amanda Callister"
LOCAL C_EMAIL := "amanda.callister@exemplo.com.br"
LOCAL C_CPF := "123.456.789-09"
LOCAL D_BIRTH := hb_SToD("19850315")
LOCAL D_REG := hb_SToD("20241102")
LOCAL C_CEP := "60160-230"
LOCAL C_UF := "CE"
LOCAL C_PHONE := "(85) 98765-4321"
LOCAL N_AMOUNT := 1234.50
LOCAL C_CODE := "AB12CD"

// Passed by reference: HBNAP_FORMS_BIND_STORE() writes the form values into the variables
LOCAL V_BIND := { ;
    { "name",   @C_NAME }, ;
    { "email",  @C_EMAIL }, ;
    { "cpf",    @C_CPF }, ;
    { "birth",  @D_BIRTH }, ;
    { "reg",    @D_REG }, ;
    { "cep",    @C_CEP }, ;
    { "uf",     @C_UF }, ;
    { "phone",  @C_PHONE }, ;
    { "amount", @N_AMOUNT }, ;
    { "code",   @C_CODE } ;
}

LOCAL N_I

HBNAP_FORMS_TITLE(O_FORM, "Máscaras de edição (PICTURE)")

// Positional masks (PICTURE). Empty positions are shown with '_'
HBNAP_FORMS_EDIT_MASK(O_FORM, "cpf", "999.999.999-99", HBNAP_MASK_PICTURE)
HBNAP_FORMS_EDIT_MASK(O_FORM, "cep", "99999-999", HBNAP_MASK_PICTURE)
HBNAP_FORMS_EDIT_MASK(O_FORM, "phone", "(99) 99999-9999", HBNAP_MASK_PICTURE)
HBNAP_FORMS_EDIT_MASK(O_FORM, "code", "@! NNNNNN", HBNAP_MASK_PICTURE)

// Date masks: the picture comes from the application settings (SET DATE, SET CENTURY)
// SET DATE BRITISH + SET CENTURY ON --> "99/99/9999"
HBNAP_FORMS_EDIT_MASK(O_FORM, "birth", NIL, HBNAP_MASK_DATE)
HBNAP_FORMS_EDIT_MASK(O_FORM, "reg", NIL, HBNAP_MASK_DATE)

// ComboBox also supports masks (only the edit part)
HBNAP_FORMS_ITEM_LIST(O_FORM, "uf", V_UF)
HBNAP_FORMS_EDIT_MASK(O_FORM, "uf", "@! AA", HBNAP_MASK_PICTURE)

// Numeric mask. '$' is a fill character in numeric masks, so it must be escaped
HBNAP_FORMS_EDIT_MASK(O_FORM, "amount", "@E R\$ 999,999,999.99", HBNAP_MASK_NUMBER)

// Initial values: variables --> form. Masks must be set before (the text is fitted into the mask)
// Dates are formatted with SET DATE and numbers with the numeric mask ("R$ 1.234,50")
HBNAP_FORMS_BIND(O_FORM, V_BIND)

// OnChange: validate the field and show/hide its error icon. Never keeps the focus
FOR N_I := 1 TO Len(V_FIELDS)
    HBNAP_FORMS_ONCHANGE(O_FORM, V_FIELDS[N_I][FLD_CELL], ONCHANGE_BLOCK(O_FORM, V_FIELDS[N_I]))
NEXT

// [DOWN] in date fields: calendar under the edit. Only when the edit has the focus
HBNAP_FORMS_ONKEY(O_FORM, "birth", HBNAP_KEY_DOWN, 0, {|| SELECIONAR_DATA(O_FORM, V_FIELDS[AScan(V_FIELDS, {|F| F[FLD_CELL] == "birth" })]) })
HBNAP_FORMS_ONKEY(O_FORM, "reg", HBNAP_KEY_DOWN, 0, {|| SELECIONAR_DATA(O_FORM, V_FIELDS[AScan(V_FIELDS, {|F| F[FLD_CELL] == "reg" })]) })

// Initial state of error icons (OnChange is not launched by HBNAP_FORMS_BIND)
VALIDA_FORM(O_FORM, V_FIELDS)

// Save: global validation. The form is closed only if all fields are correct
HBNAP_FORMS_ONCLICK(O_FORM, "salvar_button", {|| SALVAR(O_FORM, V_FIELDS) })
HBNAP_FORMS_ONCLICK(O_FORM, "salvar_tool", {|| SALVAR(O_FORM, V_FIELDS) })

// Cut: clear all fields
HBNAP_FORMS_ONCLICK(O_FORM, "cortar_tool", {|| LIMPAR(O_FORM, V_FIELDS) })

IF HBNAP_FORMS_MODAL(O_FORM, O_PARENT_FORM) == 1
    // Saved: the variables have the form values, each one with its type
    INFO_MESSAGE_BOX( ;
        "Dados salvos nas variáveis Harbour:" + hb_eol() + hb_eol() + ;
        "Nome (C): " + C_NAME + hb_eol() + ;
        "E-mail (C): " + C_EMAIL + hb_eol() + ;
        "CPF (C): " + C_CPF + hb_eol() + ;
        "Data nascimento (D): " + DToC(D_BIRTH) + hb_eol() + ;
        "Data cadastro (D): " + DToC(D_REG) + hb_eol() + ;
        "CEP (C): " + C_CEP + hb_eol() + ;
        "UF (C): " + C_UF + hb_eol() + ;
        "Telefone (C): " + C_PHONE + hb_eol() + ;
        "Valor (N): " + LTrim(Str(N_AMOUNT, 15, 2)) + hb_eol() + ;
        "Código (C): " + C_CODE, O_PARENT_FORM)
ENDIF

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
    // Form --> variables (converted to the type of each variable)
    HBNAP_FORMS_BIND_STORE(O_FORM)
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
// Calendar popup (DateView.nfm) under the date edit. [ESC] ignores the date, [RETURN] assigns it
STAT FUNC SELECIONAR_DATA(O_FORM, V_FIELD)
********************************
LOCAL C_CELL := V_FIELD[FLD_CELL]
LOCAL V_FRAME := HBNAP_FORMS_CONTROL_FRAME(O_FORM, C_CELL)   // { x, y, width, height } in screen
LOCAL O_POPUP := HBNAP_FORMS_LOAD(DIRET_FORMS() + "DateView.nfm", DIRET_FORMS(), hb_bitOr(HBNAP_FORMS_POPUP, HBNAP_FORMS_CLOSE_ON_ESC, HBNAP_FORMS_CLOSE_ON_RETURN))
LOCAL D_DATE := CToD(HBNAP_FORMS_GET_TEXT(O_FORM, C_CELL))

// Empty or invalid date in the edit: the calendar starts in today
IF Empty(D_DATE)
    D_DATE := Date()
ENDIF

// The DateView is mapped to a date variable
HBNAP_FORMS_BIND(O_POPUP, { { "date", @D_DATE } })

// Just under the edit
HBNAP_FORMS_ORIGIN(O_POPUP, V_FRAME[1], V_FRAME[2] + V_FRAME[4])

IF HBNAP_FORMS_MODAL(O_POPUP, O_FORM) == HBNAP_CLOSED_BY_RETURN
    HBNAP_FORMS_BIND_STORE(O_POPUP)
    HBNAP_FORMS_SET_TEXT(O_FORM, C_CELL, DToC(D_DATE))
    // HBNAP_FORMS_SET_TEXT doesn't launch OnChange
    VALIDA_CAMPO(O_FORM, V_FIELD, HBNAP_FORMS_GET_TEXT(O_FORM, C_CELL))
ENDIF

HBNAP_FORMS_DESTROY(O_POPUP)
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
// Field validators. Receive the field value (text, or number in numeric masks) and return the error message ("" if correct)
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
// The date format comes from the application settings (SET DATE, SET CENTURY)
STAT FUNC VALIDA_DATA(C_TEXT)
********************************
LOCAL C_FORMAT := Set(_SET_DATEFORMAT)
LOCAL D_DATE

// As many digits as the format (dd/mm/yyyy --> 8)
IF Len(SO_DIGITOS(C_TEXT)) != Len(C_FORMAT) - Len(StrTran(StrTran(StrTran(Lower(C_FORMAT), "d", ""), "m", ""), "y", ""))
    RETURN "Data incompleta (" + Lower(C_FORMAT) + ")"
ENDIF

// Empty date if the day/month doesn't exist (31/02/2024)
D_DATE := CToD(C_TEXT)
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
// Receives the number (HBNAP_FORMS_GET_REAL), not the formatted text
STAT FUNC VALIDA_VALOR(N_VALUE)
********************************
IF N_VALUE <= 0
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
