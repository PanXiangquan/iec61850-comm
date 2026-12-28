/* goose.c：按发布、订阅与公共包含，编译单元与切开前相同，功能与性能不变。 */
#include "common/goose_parse.c"
#include "publisher/goose_pub.c"
#include "subscriber/goose_decode.c"
#include "subscriber/goose_apply.c"
#include "common/goose_find.c"
#include "publisher/goose_mms.c"
#include "subscriber/goose_watch.c"
#include "publisher/goose_set.c"
