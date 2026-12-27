/**
 * @file
 * @brief Implements endpoints binding for WCH USBFS device controller
 * @author Alexey Zhelonkin
 * @date 2026
 * @license MIT
 */
#ifndef ZHELE_PLATFORM_CH32_COMMON_USB_USBFS_ENDPOINTS_MANAGER_H
#define ZHELE_PLATFORM_CH32_COMMON_USB_USBFS_ENDPOINTS_MANAGER_H

#include "endpoint.h"

#include <zhele/common/template_utils/type_list.h>

#include <type_traits>

namespace Zhele::Usb
{
    /**
     * @brief Binds endpoints to hardware
     *
     * @details USBFS endpoint number is the hardware endpoint number and every endpoint
     * owns its DMA buffer in RAM, so nothing has to be allocated at run time.
     *
     * @tparam Endpoints All endpoints
     */
    template<typename... Endpoints>
    class EndpointsManager
    {
    public:
        constexpr EndpointsManager(auto endpoints) {}

        template<typename Endpoint>
        using ExtendEndpoint =
            typename std::conditional_t<Endpoint::Direction == EndpointDirection::Bidirectional,
                UsbfsBidirectionalEndpoint<Endpoint>,
            typename std::conditional_t<Endpoint::Direction == EndpointDirection::In,
                UsbfsInEndpoint<Endpoint>,
                UsbfsOutEndpoint<Endpoint>>>;

        static void Init()
        {
        }
    };

    template<typename... Ep>
    EndpointsManager(template_utils::type_list<Ep...> endpoints) -> EndpointsManager<Ep...>;

    template<typename... Endpoints>
    using EndpointsInitializer = EndpointsManager<Endpoints...>;
}

#endif // ZHELE_PLATFORM_CH32_COMMON_USB_USBFS_ENDPOINTS_MANAGER_H
