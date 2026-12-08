#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <stdint.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <sys/socket.h>
#include <sys/select.h>

static int open_can(const char *ifname)
{
    int fd = socket(AF_CAN, SOCK_RAW, CAN_RAW);
    if (fd < 0)
    {
        perror("socket");
        return -1;
    }

    unsigned idx = if_nametoindex(ifname);
    if (idx == 0)
    {
        perror("if_nametoindex");
        close(fd);
        return -1;
    }

    struct sockaddr_can addr;
    memset(&addr, 0, sizeof(addr));
    addr.can_family  = AF_CAN;
    addr.can_ifindex = idx;

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    {
        perror("bind");
        close(fd);
        return -1;
    }
    return fd;
}

static int Send_CAN(int tx, uint32_t id, uint8_t dlc, uint8_t *data)
{
    struct can_frame cf;
    uint8_t i;

    if (dlc > 8)
    {
        fprintf(stderr, "Send_CAN: dlc %u > 8\n", dlc);
        return -1;
    }

    memset(&cf, 0, sizeof(cf));
    cf.can_id  = id;
    cf.can_dlc = dlc;
    for (i = 0; i < dlc; i++)
    {
        cf.data[i] = data[i];
    }

    if (send(tx, &cf, sizeof(cf), 0) != (ssize_t)sizeof(cf))
    {
        perror("send");
        return -1;
    }

    printf("TX can0 id=0x%X dlc=%u data=", id, dlc);
    for (i = 0; i < dlc; i++)
    {
        printf("%02X ", cf.data[i]);
    }
    printf("\n");

    return 0;
}

static int Recv_CAN(int rx, struct can_frame *data)
{
    // 看门狗
    fd_set rset;
    FD_ZERO(&rset);
    FD_SET(rx, &rset);

    struct timeval tv;
    tv.tv_sec  = 1;
    tv.tv_usec = 0;

    int ret = select(rx + 1, &rset, NULL, NULL, &tv);
    if (ret == 0)
    {
        printf("RX timeout: 1s 内 can1 没收到帧\n");
        return -1;
    }
    if (ret < 0)
    {
        perror("select");
        return -1;
    }

    ssize_t n = recv(rx, data, sizeof(*data), 0);
    if (n != (ssize_t)sizeof(*data))
    {
        fprintf(stderr, "recv failed or short: %zd\n", n);
        return -1;
    }

    canid_t id = data->can_id;
    canid_t show_id;
    if (id & CAN_EFF_FLAG)
    {
        show_id = id & CAN_EFF_MASK;
    }
    else
    {
        show_id = id & CAN_SFF_MASK;
    }

    const char *eff_str;
    if (id & CAN_EFF_FLAG)
    {
        eff_str = " [EFF]";
    }
    else
    {
        eff_str = "";
    }

    const char *rtr_str;
    if (id & CAN_RTR_FLAG)
    {
        rtr_str = " [RTR]";
    }
    else
    {
        rtr_str = "";
    }

    printf("RX can1 id=0x%X%s%s dlc=%u data=",
           show_id, eff_str, rtr_str, data->can_dlc);

    int i;
    for (i = 0; i < data->can_dlc; i++)
    {
        printf("%02X ", data->data[i]);
    }
    printf("\n");

    return 0;
}

static int Filter_CAN(int rx, uint32_t id, canid_t mask)
{
    struct can_filter flt;

    flt.can_id   = id;
    flt.can_mask = mask;

    if (setsockopt(rx, SOL_CAN_RAW, CAN_RAW_FILTER, &flt, sizeof(flt)) < 0)
    {
        perror("setsockopt CAN_RAW_FILTER");
        return -1;
    }

    return 0;
}

/// @NOTE 主函数：在 can0 上周期向 STM32 发送标准帧 ID=0x123，
///       STM32 收到后会翻转 PC13 板载 LED
///      端波特率为 1Mbps
/// @param  无
/// @return 0 正常，1 失败
int main(void)
{

    int tx = open_can("can0");
    if (tx < 0)
    {
        return 1;
    }

    /* STM32 滤波器只接收标准帧 ID=0x123 */
    uint8_t DATA[2] = {0xAA, 0xBB};

    while (1)
    {
        if (Send_CAN(tx, 0x123, 2, DATA) != 0)
        {
            break;
        }
        sleep(1);
    }

    close(tx);
    return 0;
}
