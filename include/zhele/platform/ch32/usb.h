/**
 * @file
 * USB device for CH32 — dispatches to the correct family implementation.
 */
#ifndef ZHELE_PLATFORM_CH32_USB_H
#define ZHELE_PLATFORM_CH32_USB_H

#include "platform_detector.h"

#if defined(ZHELE_CH32_FAMILY_V2)
#  include "v2/usb.h"
#elif defined(ZHELE_CH32_FAMILY_X0)
#  include "x0/usb.h"
#else
#  error "Zhele: USB is not implemented for this CH32 family yet."
#endif

#endif // ZHELE_PLATFORM_CH32_USB_H
