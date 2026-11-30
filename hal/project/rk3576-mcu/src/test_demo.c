/* SPDX-License-Identifier: BSD-3-Clause */
/*
 * Copyright (c) 2023 Rockchip Electronics Co., Ltd.
 */

#include "hal_bsp.h"
#include "hal_base.h"
#include "unity_runner.h"
#include <stdlib.h>

/********************* Private MACRO Definition ******************************/
//#define GPIO_TEST
//#define PWM_TEST
//#define RPMSG_LINUX_TEST
//#define PERF_TEST
//#define SOFTIRQ_TEST
//#define SYSTICK_TEST
//#define TIMER_TEST
//#define TIMER_INTMUX_TEST

/********************* Private Structure Definition **************************/

/********************* Private Variable Definition ***************************/

/********************* Private Function Definition ***************************/

/************************************************/
/*                                              */
/*                 HW Borad config              */
/*                                              */
/************************************************/

/* TODO: Set Module IOMUX Function Here */

/************************************************/
/*                                              */
/*                  GPIO_TEST             */
/*                                              */
/************************************************/
#ifdef GPIO_TEST
static void gpio3_isr(uint32_t irq, void *args)
{
    printf("GPIO3C7 interrupt triggered!\n");
    HAL_GPIO_IRQHandler(GPIO3, GPIO_BANK3);
}

static HAL_Status c7_call_back(eGPIO_bankId bank, uint32_t pin, void *args)
{
    printf("GPIO3C7 callback!\n");

    return HAL_OK;
}

static void gpio_test(void)
{
    uint32_t level;

    /* set pinctrl function */
    HAL_PINCTRL_SetParam(GPIO_BANK3,
                         GPIO_PIN_C7,
                         PIN_CONFIG_MUX_FUNC0);
    
    printf("test_gpio pull UP\n");
    HAL_PINCTRL_SetParam(GPIO_BANK3,
                         GPIO_PIN_C7,
                         PIN_CONFIG_PUL_UP);
    HAL_DelayMs(600);
    printf("test_gpio pull DOWN\n");
    HAL_PINCTRL_SetParam(GPIO_BANK3,
                         GPIO_PIN_C7,
                         PIN_CONFIG_PUL_DOWN);
    HAL_DelayMs(600);

    /* Test GPIO output */
    HAL_GPIO_SetPinDirection(GPIO3, GPIO_PIN_C7, GPIO_OUT);
    level = HAL_GPIO_GetPinLevel(GPIO3, GPIO_PIN_C7);
    printf("test gpio 3c7 level = %" PRId32 "\n", level);
    HAL_DelayMs(600);
    HAL_GPIO_SetPinLevel(GPIO3, GPIO_PIN_C7, GPIO_HIGH);
    level = HAL_GPIO_GetPinLevel(GPIO3, GPIO_PIN_C7);
    printf("test_gpio 3c7 output high level = %" PRId32 "\n", level);
    HAL_DelayMs(600);
    HAL_GPIO_SetPinLevel(GPIO3, GPIO_PIN_C7, GPIO_LOW);
    level = HAL_GPIO_GetPinLevel(GPIO3, GPIO_PIN_C7);
    printf("test_gpio 3c7 output low level = %" PRId32 "\n", level);
    HAL_DelayMs(600);
    
    /* Test GPIO Input */
	HAL_GPIO_SetPinDirection(GPIO3, GPIO_PIN_C7, GPIO_IN);
	HAL_PINCTRL_SetParam(GPIO_BANK3,GPIO_PIN_C7,PIN_CONFIG_PUL_UP);
	level = HAL_GPIO_GetPinLevel(GPIO3, GPIO_PIN_C7);
    printf("test_gpio 3c7 input level = %" PRId32 "\n", level);
	HAL_DelayMs(600);

    /* Test GPIO interrupt */
    HAL_GPIO_SetPinDirection(GPIO3, GPIO_PIN_C7, GPIO_IN);
	HAL_PINCTRL_SetParam(GPIO_BANK0,GPIO_PIN_C7,PIN_CONFIG_PUL_UP);
    HAL_INTMUX_SetIRQHandler(GPIO3_IRQn, gpio3_isr, NULL);
    HAL_IRQ_HANDLER_SetGpioIRQHandler(GPIO_BANK0, GPIO_PIN_C7, c7_call_back, NULL);
    HAL_INTMUX_EnableIRQ(GPIO3_IRQn);
    HAL_GPIO_SetIntType(GPIO3, GPIO_PIN_C7, GPIO_INT_TYPE_EDGE_FALLING);
    HAL_GPIO_EnableIRQ(GPIO3, GPIO_PIN_C7);
    printf("test gpio interrupt ready\n");
}
#endif

/************************************************/
/*                                              */
/*                  PWM_TEST                    */
/*                                              */
/************************************************/
#ifdef PWM_TEST
static struct PWM_HANDLE hal_pwm1_handle;
struct HAL_PWM_CONFIG hal_channel0_config = {
    .channel = 0,
    .periodNS = 1000000,    //频率：1KHz
    .dutyNS = 500000,       //占空比：50%
    .polarity = false,
};

struct HAL_PWM_CONFIG hal_channel1_config = {
    .channel = 1,
    .periodNS = 1000000,
    .dutyNS = 200000,
    .polarity = false,
};

static void HAL_IOMUX_PWM1_Config(void)
{
    HAL_PINCTRL_SetIOMUX(GPIO_BANK2, GPIO_PIN_C0, PIN_CONFIG_MUX_FUNC13);
    HAL_PINCTRL_SetIOMUX(GPIO_BANK2, GPIO_PIN_C1, PIN_CONFIG_MUX_FUNC13);
}

static void pwm_isr(uint32_t irq, void *args)
{
    struct PWM_HANDLE *pPWM = (struct PWM_HANDLE *)args;
    uint32_t i;

    for (i = 0; i < pPWM->channelNum; i++) {
        HAL_PWM_ChannelIRQHandler(pPWM, i);
        if (pPWM->pChHandle[i].mode == HAL_PWM_CAPTURE) {
            printf("chanel%d pos cycles = %ld and neg cycles = %ld\n", i,
                   pPWM->pChHandle[i].result.posCycles, pPWM->pChHandle[i].result.negCycles);
        }
    }
}

static void pwm_test(void)
{
    uint8_t channel_mask;
    uint64_t result;

    printf("pwm_test: test start:\n");

    HAL_CRU_ClkSetFreq(g_pwm1Dev.clkID, 100000000); 
    uint32_t hal_pwm1_clk = HAL_CRU_ClkGetFreq(g_pwm1Dev.clkID);

    if (hal_pwm1_clk < 100000000) {
        hal_pwm1_clk = 100000000;
        printf("PWM1 clock fallback to 100MHz\n");
    }
    printf("HAL_CRU_ClkGetFreq returned: %u Hz\n", hal_pwm1_clk);

    HAL_PWM_Init(&hal_pwm1_handle, g_pwm1Dev.pReg, hal_pwm1_clk);
    HAL_IOMUX_PWM1_Config();

    channel_mask = HAL_BIT(hal_channel0_config.channel) |
                   HAL_BIT(hal_channel1_config.channel);
    HAL_PWM_GlobalLock(&hal_pwm1_handle, channel_mask);

    HAL_PWM_SetConfig(&hal_pwm1_handle, hal_channel0_config.channel, &hal_channel0_config);
    HAL_PWM_SetConfig(&hal_pwm1_handle, hal_channel1_config.channel, &hal_channel1_config);

    HAL_PWM_SetOutputOffset(&hal_pwm1_handle, hal_channel0_config.channel, 20000);
    HAL_PWM_SetOutputOffset(&hal_pwm1_handle, hal_channel1_config.channel, 30000);

    HAL_PWM_Enable(&hal_pwm1_handle, hal_channel0_config.channel, HAL_PWM_CONTINUOUS);
    HAL_PWM_Enable(&hal_pwm1_handle, hal_channel1_config.channel, HAL_PWM_CAPTURE);
    HAL_PWM_GlobalUnlock(&hal_pwm1_handle, channel_mask);
}
#endif

/************************************************/
/*                                              */
/*              RPMSG_LINUX_TEST                */
/*                                              */
/************************************************/
#ifdef RPMSG_LINUX_TEST
#include "rpmsg_lite.h"
#include "rpmsg_ns.h"

// CPU0 as master and MCU as remote.
#define MASTER_ID ((uint32_t)0)
#define REMOTE_ID ((uint32_t)4)

// define remote endpoint id for test
#define RPMSG_HAL_REMOTE_TEST_EPT      0x4004U
#define RPMSG_HAL_REMOTE_TEST_EPT_NAME "rpmsg-mcu0-test"

#define RPMSG_HAL_TEST_MSG "Rockchip rpmsg linux test!"

/* TODO: These are defined in the linked script gcc_arm.ld.S */
extern uint32_t __linux_share_rpmsg_start__[];
extern uint32_t __linux_share_rpmsg_end__[];

#define RPMSG_LINUX_MEM_BASE ((uint32_t)&__linux_share_rpmsg_start__)
#define RPMSG_LINUX_MEM_END  ((uint32_t)&__linux_share_rpmsg_end__)
#define RPMSG_LINUX_MEM_SIZE (2UL * RL_VRING_OVERHEAD)

struct rpmsg_block_t {
    uint32_t len;
    uint8_t buffer[496 - 4];
};

struct rpmsg_info_t {
    struct rpmsg_lite_instance *instance;
    struct rpmsg_lite_endpoint *ept;
    uint32_t cb_sta;    // callback status flags
    void * private;
    uint32_t m_ept_id;
};

static void rpmsg_share_mem_check(void)
{
    if ((RPMSG_LINUX_MEM_BASE + RPMSG_LINUX_MEM_SIZE) > RPMSG_LINUX_MEM_END) {
        printf("share memory size error!\n");
        while (1) {
            ;
        }
    }
}

rpmsg_ns_new_ept_cb rpmsg_ns_cb(uint32_t new_ept, const char *new_ept_name, uint32_t flags, void *user_data)
{
    char ept_name[RL_NS_NAME_SIZE];

    strncpy(ept_name, new_ept_name, RL_NS_NAME_SIZE);
    printf("rpmsg remote: new_ept-0x%" PRIx32 " name-%s\n", new_ept, ept_name);
}

static int32_t remote_ept_cb(void *payload, uint32_t payload_len, uint32_t src, void *priv)
{
    int ret;
    struct rpmsg_info_t *info = (struct rpmsg_info_t *)priv;
    struct rpmsg_block_t *block = (struct rpmsg_block_t *)info->private;

    info->m_ept_id = src;
    block->len = payload_len;
    memcpy(block->buffer, payload, payload_len);
    info->cb_sta = 1;
	printf("rpmsg remote rx msg: %s\n", block->buffer);
    ret = rpmsg_lite_send(info->instance, info->ept, info->m_ept_id, RPMSG_HAL_TEST_MSG, strlen(RPMSG_HAL_TEST_MSG), RL_BLOCK);

    if (ret) {
        printf("rpmsg_lite_send error!\n");
    }

    return ret;
}

static void rpmsg_linux_test(void)
{
    uint32_t master_id, remote_id;
    struct rpmsg_info_t *info;
    struct rpmsg_block_t *block;
    uint32_t ept_flags;
    void *ns_cb_data;

    rpmsg_share_mem_check();
    master_id = MASTER_ID;
    remote_id = REMOTE_ID;
    printf("rpmsg remote: remote core cpu_id-%" PRId32 "\n", remote_id);
//    printf("rpmsg remote: shmem_base-0x%" PRIx32 " shmem_end-%" PRIx32 "\n", RPMSG_LINUX_MEM_BASE, RPMSG_LINUX_MEM_END);

    info = malloc(sizeof(struct rpmsg_info_t));
    if (info == NULL) {
        printf("info malloc error!\n");
        while (1) {
            ;
        }
    }
    info->private = malloc(sizeof(struct rpmsg_block_t));
    if (info->private == NULL) {
        printf("info malloc error!\n");
        while (1) {
            ;
        }
    }
	
	block = (struct rpmsg_block_t *)info->private;
	memset(block->buffer,0,492);

    info->instance = rpmsg_lite_remote_init((void *)RPMSG_LINUX_MEM_BASE, RL_PLATFORM_SET_LINK_ID(master_id, remote_id), RL_NO_FLAGS);
    rpmsg_lite_wait_for_link_up(info->instance);
    printf("rpmsg remote: link up! link_id-0x%" PRIx32 "\n", info->instance->link_id);
    rpmsg_ns_bind(info->instance, rpmsg_ns_cb, &ns_cb_data);
    info->ept = rpmsg_lite_create_ept(info->instance, RPMSG_HAL_REMOTE_TEST_EPT, remote_ept_cb, info);
    ept_flags = RL_NS_CREATE;
    rpmsg_ns_announce(info->instance, info->ept, RPMSG_HAL_REMOTE_TEST_EPT_NAME, ept_flags);
    while (info->cb_sta != 1) {
    }
    rpmsg_lite_send(info->instance, info->ept, info->m_ept_id, RPMSG_HAL_TEST_MSG, sizeof(RPMSG_HAL_TEST_MSG), RL_BLOCK);
}
#endif


/************************************************/
/*                                              */
/*                  PERF_TEST                   */
/*                                              */
/************************************************/
#ifdef PERF_TEST
#include "benchmark.h"

uint32_t g_sum = 0;

static void perf_test(void)
{
    uint32_t loop = 1000, size = 64 * 1024;
    uint32_t *ptr;
    uint32_t time_start, time_end, time_ms;

    printf("Perftest Start:\n");
    benchmark_main();

    printf("memset test start:\n");
    ptr = (uint32_t *)malloc(size);
    if (ptr) {
        time_start = HAL_GetTick();
        for (int i = 0; i < loop; i++) {
            memset(ptr, i, size);
        }
        time_end = HAL_GetTick();
        time_ms = time_end - time_start;
        printf("memset bw=%" PRId32 "KB/s, time_ms=%d\n",
               1000 * (size * loop / 1024) / time_ms, time_ms);

        /* prevent optimization */
        for (int i = 0; i < size / sizeof(uint32_t); i++) {
            g_sum += ptr[i];
        }
        printf("sum=%d\n", g_sum);
        free(ptr);
    }
    printf("memset test end\n");

    printf("Perftest End:\n");
}
#endif

/************************************************/
/*                                              */
/*                SOFTIRQ_TEST                  */
/*                                              */
/************************************************/
#ifdef SOFTIRQ_TEST
static void soft_isr(void)
{
    printf("softirq_test: enter isr\n");
}

static void softirq_test(void)
{
    printf("softirq_test start\n");
    HAL_NVIC_SetIRQHandler(31, soft_isr);
    HAL_NVIC_EnableIRQ(31);

    HAL_DelayMs(4000);
    HAL_NVIC_SetPendingIRQ(31);
}
#endif

/************************************************/
/*                                              */
/*                SYSTICK_TEST                  */
/*                                              */
/************************************************/
#ifdef SYSTICK_TEST

#define SYSTICK_CORE_RATE 396000000 /* BUS M0 396MHz */

static int systick_int_count = 0;
static uint32_t systick_latency_sum = 0;
static uint32_t systick_latency_max = 0;

static void systick_isr(void)
{
    uint32_t count_reload, count;
    uint32_t latency;

    count_reload = SysTick->VAL;
    count = SYSTICK_CORE_RATE / 100 - 1 - count_reload;
    latency = 1000 * count / (SYSTICK_CORE_RATE / 1000000);
    systick_int_count++;
    systick_latency_sum += latency;
    systick_latency_max = systick_latency_max > latency ? systick_latency_max : latency;
    if (systick_int_count == 100) {
        printf("systick_test: latency=%" PRId32 "ns(count=%" PRId32 ")\n", latency, count);
        printf("systick_test: latency avg=%dns,max=%dns\n", systick_latency_sum / systick_int_count, systick_latency_max);
        systick_int_count = 0;
        systick_latency_sum = 0;
        systick_latency_max = 0;
        HAL_SYSTICK_Disable();
    }
}

static void systick_test(void)
{
    printf("softirq_test start\n");
    HAL_NVIC_SetIRQHandler(SysTick_IRQn, systick_isr);
    HAL_NVIC_SetPriority(SysTick_IRQn, 0, 0);
    HAL_SYSTICK_CLKSourceConfig(HAL_SYSTICK_CLKSRC_CORE);
    HAL_SYSTICK_Config((SYSTICK_CORE_RATE / 100) - 1);
    HAL_SYSTICK_Enable();
}
#endif

/************************************************/
/*                                              */
/*                  TIMER_TEST                  */
/*                                              */
/************************************************/
#ifdef TIMER_TEST
static int timer_int_count = 0;
static uint32_t latency_sum = 0;
static uint32_t latency_max = 0;
struct TIMER_REG *test_timer = TIMER10;

static void timer_isr(void)
{
    uint32_t count;
    uint32_t latency;

    count = (uint32_t)HAL_TIMER_GetCount(test_timer);
    if (count < 1000000) {
        /* 24M timer: 41.67ns per count */
        latency = count * 41;
        timer_int_count++;
        printf("timer_test: latency=%" PRId32 "ns(count=%" PRId32 ")\n", latency, count);
        latency_sum += latency;
        latency_max = latency_max > latency ? latency_max : latency;
    }

    if (timer_int_count == 100) {
        printf("timer_test: latency avg=%dns,max=%dns\n", latency_sum / timer_int_count, latency_max);
        timer_int_count = 0;
        latency_sum = 0;
        latency_max = 0;
        HAL_TIMER_ClrInt(test_timer);
        HAL_TIMER_Stop_IT(test_timer);
    }

    HAL_TIMER_ClrInt(test_timer);
}

static void timer_test(void)
{
    uint64_t start, end;
    uint32_t count;

    printf("timer_test start\n");
    start = HAL_GetSysTimerCount();
    HAL_DelayUs(1000000);
    end = HAL_GetSysTimerCount();
    count = (uint32_t)(end - start);
    printf("sys_timer 1s count: %" PRId32 "(%lld, %lld)\n", count, start, end);

    HAL_TIMER_Init(test_timer, TIMER_FREE_RUNNING);
    HAL_TIMER_SetCount(test_timer, 2000000000);
    HAL_TIMER_Start(test_timer);
    start = HAL_TIMER_GetCount(test_timer);
    HAL_DelayUs(1000000);
    end = HAL_TIMER_GetCount(test_timer);
    count = (uint32_t)(end - start);
    printf("test_timer 1s count: %" PRId32 "(%lld, %lld)\n", count, start, end);
    HAL_TIMER_Stop(test_timer);

    HAL_NVIC_SetIRQHandler(TIMER10_IRQn, timer_isr);
    HAL_NVIC_EnableIRQ(TIMER10_IRQn);
    printf("timer_test: 1s interrupt start\n");
    HAL_TIMER_Init(test_timer, TIMER_FREE_RUNNING);
    HAL_TIMER_SetCount(test_timer, 24000000);
    HAL_TIMER_Start_IT(test_timer);
}
#endif

/************************************************/
/*                                              */
/*              TIMER_INTMUX_TEST               */
/*                                              */
/************************************************/
#ifdef TIMER_INTMUX_TEST
static int timer_int_count = 0;
static uint32_t latency_sum = 0;
static uint32_t latency_max = 0;
struct TIMER_REG *test_timer = TIMER8;

static void timer_isr(uint32_t irq, void *args)
{
    uint32_t count;
    uint32_t latency;

    count = (uint32_t)HAL_TIMER_GetCount(test_timer);
    /* 24M timer: 41.67ns per count */
    latency = count * 41;
    printf("timer_test: latency=%" PRId32 "ns(count=%" PRId32 ")\n", latency, count);
    timer_int_count++;
    latency_sum += latency;
    latency_max = latency_max > latency ? latency_max : latency;
    if (timer_int_count == 100) {
        printf("timer_test: latency avg=%dns,max=%dns\n", latency_sum / timer_int_count, latency_max);
        timer_int_count = 0;
        latency_sum = 0;
        latency_max = 0;
        HAL_TIMER_ClrInt(test_timer);
        HAL_TIMER_Stop_IT(test_timer);
    }

    HAL_TIMER_ClrInt(test_timer);
}

static void timer_test(void)
{
    uint64_t start, end;
    uint32_t count;

    printf("timer_test start\n");
    start = HAL_GetSysTimerCount();
    HAL_DelayUs(1000000);
    end = HAL_GetSysTimerCount();
    count = (uint32_t)(end - start);
    printf("sys_timer 1s count: %" PRId32 "(%lld, %lld)\n", count, start, end);

    HAL_TIMER_Init(test_timer, TIMER_FREE_RUNNING);
    HAL_TIMER_SetCount(test_timer, 2000000000);
    HAL_TIMER_Start(test_timer);
    start = HAL_TIMER_GetCount(test_timer);
    HAL_DelayUs(1000000);
    end = HAL_TIMER_GetCount(test_timer);
    count = (uint32_t)(end - start);
    printf("test_timer 1s count: %" PRId32 "(%lld, %lld)\n", count, start, end);
    HAL_TIMER_Stop(test_timer);

    HAL_INTMUX_SetIRQHandler(TIMER8_IRQn, timer_isr, NULL);
    HAL_INTMUX_EnableIRQ(TIMER8_IRQn);
    printf("timer_test: 1s interrupt start\n");
    HAL_TIMER_Init(test_timer, TIMER_FREE_RUNNING);
    HAL_TIMER_SetCount(test_timer, 24000000);
    HAL_TIMER_Start_IT(test_timer);
}
#endif

void test_demo(void)
{

#ifdef GPIO_TEST
    gpio_test();
#endif

#ifdef PWM_TEST
    pwm_test();
#endif

#if defined(RPMSG_LINUX_TEST)
    rpmsg_linux_test();
#endif

#ifdef PERF_TEST
    perf_test();
#endif

#ifdef SOFTIRQ_TEST
    softirq_test();
#endif

#ifdef SYSTICK_TEST
    systick_test();
#endif

#ifdef TIMER_TEST
    timer_test();
#endif

#ifdef TIMER_INTMUX_TEST
    timer_test();
#endif
}
