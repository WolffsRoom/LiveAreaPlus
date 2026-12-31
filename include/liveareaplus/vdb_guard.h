#ifndef LP_VDB_GUARD_H
#define LP_VDB_GUARD_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum {LP_VDB_CLEAR=0,LP_VDB_ACTIVE=1,LP_VDB_RESTART=2};
typedef struct {uint64_t boot_seconds,uptime;} LpVdbSession;
typedef struct {int state;unsigned references,changed;char config[2][32],backup[2][160];} LpVdbReport;
struct FmTaiFileIo;
int lp_vdb_check(const struct FmTaiFileIo*,const LpVdbSession*,LpVdbReport*);
int lp_vdb_disable(const struct FmTaiFileIo*,const LpVdbSession*,const char*nonce,LpVdbReport*);
int lp_vdb_check_vita(LpVdbReport*);
int lp_vdb_disable_vita(LpVdbReport*);
#ifdef __cplusplus
}
#endif
#endif
