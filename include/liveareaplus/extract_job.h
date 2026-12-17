#ifndef LP_EXTRACT_JOB_H
#define LP_EXTRACT_JOB_H
#include <stdint.h>
#include <stddef.h>
#include "core/source_proof.h"
#define LP_EXTRACT_ROOT "ux0:data/LiveAreaPlusService/extract-v1"
#define LP_EXTRACT_READY "ux0:data/LiveAreaPlusService/extract.ready"
#define LP_EXTRACT_TAG "LiveAreaExtract1"
#define LP_EXTRACT_MAGIC 0x3158454cu
enum { LP_EXTRACT_QUEUED,LP_EXTRACT_RUNNING,LP_EXTRACT_COMMIT,LP_EXTRACT_DONE,LP_EXTRACT_ERROR };
typedef struct {uint32_t magic,version,token,state;int32_t result;uint32_t reserved;uint64_t source_size,total,written,created;FmSourceProof proof;char source[1024],destination[1024],title[128];} LpExtractJob;
#ifdef __cplusplus
extern "C" {
#endif
int lp_extract_valid(const LpExtractJob*);
int lp_extract_destination(const char*);
void lp_extract_path(char*,size_t,uint32_t,const char*);
int lp_extract_read(uint32_t,LpExtractJob*);
int lp_extract_save(const LpExtractJob*);
int lp_extract_source_busy(const char*);
int lp_extract_probe(void);
void lp_extract_prune(void);
void lp_extract_ready_tick(void);
void lp_extract_poll(volatile int*);
#ifdef __cplusplus
}
#endif
#endif
