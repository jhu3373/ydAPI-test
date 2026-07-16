#include <unistd.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <thread>
#include <chrono>

#include "../include/500/ydApi.h"
#include "../include/500/ydError.h"

void bindCurrentThreadToCore(int core_id) {
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(core_id, &cpuset);

    pthread_t current_thread = pthread_self();
    int rc = pthread_setaffinity_np(current_thread, sizeof(cpu_set_t), &cpuset);
    if (rc != 0) {
        fprintf(stderr, "Error setting CPU affinity: %s\n", strerror(errno));
    } else {
        printf("Thread bound to CPU %d\n", core_id);
    }
}


class MyYDListener: public YDListener
{
private:
    YDExtendedApi *m_pApi;
    const char *m_username,*m_password;
    const YDInstrument *ydInstrument;
    const YDExchange *ydExchange;
    const YDAccount *myAccount;

public:
    MyYDListener(YDExtendedApi *pApi,const char *username,const char *password)
    {
        m_pApi=pApi;
        m_username=username;
        m_password=password;
    }
    virtual void notifyReadyForLogin(bool hasLoginFailed)
    {
        if (!m_pApi->login(m_username,m_password,NULL,NULL))
        {
            printf("can not login\n");
            exit(1);
        }
    }
    virtual void notifyLogin(int errorNo, int maxOrderRef, bool isMonitor)
    {
        if (errorNo==0)
        {
            printf("login successfully\n");
        }
        else
        {
            printf("login failed, errorNo=%d\n",errorNo);
            exit(1);
        }
    }
    virtual void notifyFinishInit(void)
    {
        printf("finish init.\n");
    }

    virtual void notifyCaughtUp(void)
    {
        bindCurrentThreadToCore(7);
        printf("finish caught up.\n");
        ydInstrument=m_pApi->getInstrumentByID("600001.SH");

        YDInputOrder inputOrder;
        memset(&inputOrder,0,sizeof(inputOrder));
        inputOrder.YDOrderFlag=YD_YOF_Normal;
        inputOrder.OrderType=YD_ODT_Limit;
        inputOrder.Direction=YD_D_Buy;
        inputOrder.OffsetFlag=YD_OF_Open;
        inputOrder.HedgeFlag=YD_HF_Speculation;
        inputOrder.Price=80.35;
        inputOrder.OrderVolume=ydInstrument->QtyUnit;
        inputOrder.OrderRef=1;

        for (int i = 0; i < 10; ++i) {
            long long beginTime = getYDNanoTimestamp();
            m_pApi->insertOrder(&inputOrder, ydInstrument);
            long long endTime = getYDNanoTimestamp();

            printf("Run %d: %lld ns\n", i + 1, (endTime - beginTime));

            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }

    virtual void notifyResponse(int errorNo, int requestType)
    {
        printf("Error Number: %d, Request Type: %d\n", errorNo, requestType);
    }

    virtual void notifyBeforeApiDestroy(void)
    {
        printf("Start destroying.\n");
    }

    virtual void notifyAfterApiDestroy(void)
    {
        printf("Finish destorying.\n");
    }

    void notifyChangePassword(int errorNo)
    {
        printf("Password changed, Error number: %d\n", errorNo);
    }
};


void startMyExample(const char *configFilename,const char *username,const char *password)
{
    YDExtendedApi *pApi=makeYDExtendedApi(configFilename);
    if (pApi==NULL)
    {
        printf("can not create API\n");
        exit(1);
    }
    MyYDListener *pListener=new MyYDListener(pApi,username,password);
    if (!pApi->start(pListener))
    {
        printf("can not start API\n");
        exit(1);
    }
}

int main(int argc, char *argv[])
{
    if (argc != 4)
    {
        printf("%s <config file> <username> <password>\n", argv[0]);
        return 1;
    }

    startMyExample(argv[1], argv[2], argv[3]);

    for (;;)
    {
#ifdef WINDOWS
        Sleep(1000);
#else
        usleep(1000000);
#endif
    }
    return 0;
}
