/**
 * @file RteStub_Common.h
 * @brief Helpers shared by the hand-written RTE stubs (CMock style).
 *
 * Conventions used by all Rte_Stub_<Swc>.h headers:
 *   <Api>_value  value injected into the SWC (Rte_Read / OUT parameter of Rte_Call)
 *   <Api>_ret    return code of the API (default RTE_E_OK)
 *   <Api>_calls  number of invocations since the last Reset / ClearCaptures
 *   <Api>_last   last value written / passed as IN argument
 *   <Api>_hist   the most recent RTESTUB_HIST_LEN written values, oldest first;
 *                <Api>_hist_n is the number of valid entries (<= RTESTUB_HIST_LEN),
 *                the newest entry is <Api>_hist[<Api>_hist_n - 1]
 *   <Api>_cb     optional callback; if non-NULL its return value replaces
 *                <Api>_ret and it may compute / overwrite the OUT value
 */
#ifndef RTESTUB_COMMON_H
#define RTESTUB_COMMON_H

#include "Rte_Type.h"

#define RTESTUB_HIST_LEN 16U

/** Append val to a history array, dropping the oldest entry if it is full. */
#define RTESTUB_HIST_PUSH(hist, n, val)                      \
  do {                                                       \
    if ((n) < RTESTUB_HIST_LEN) {                            \
      (hist)[(n)] = (val);                                   \
      (n)++;                                                 \
    } else {                                                 \
      uint8 i_;                                              \
      for (i_ = 1U; i_ < RTESTUB_HIST_LEN; i_++) {           \
        (hist)[i_ - 1U] = (hist)[i_];                        \
      }                                                      \
      (hist)[RTESTUB_HIST_LEN - 1U] = (val);                 \
    }                                                        \
  } while (0)

#endif /* RTESTUB_COMMON_H */
