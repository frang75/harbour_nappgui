/* Embedded layouts read from disk */

#include "nflib.hxx"

__EXTERN_C

_nflib_api FEmbeds *fembeds_read(const FForm *form, const char_t *embed_path, String **error);

_nflib_api void fembeds_destroy(FEmbeds **embeds);

_nflib_api const FLayout *fembeds_layout(const FEmbeds *embeds, const char_t *path);

__END_C
