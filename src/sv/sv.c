/* sv.c：按发布、订阅与公共包含，编译单元与切开前相同，功能与性能不变。 */
#include "common/sv_pack.c"
#include "publisher/sv_pub.c"
#include "publisher/sv_query.c"
#include "subscriber/sv_decode.c"
#include "subscriber/sv_live.c"
#include "common/sv_find.c"
#include "publisher/sv_set.c"
