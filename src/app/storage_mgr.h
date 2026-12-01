#ifndef STORAGE_MGR_H
#define STORAGE_MGR_H

#include <stdint.h>

void storage_mgr_init(void);
void storage_mgr_poll(uint32_t now_ms);
void storage_mgr_request_refresh(void);

#endif /* STORAGE_MGR_H */
