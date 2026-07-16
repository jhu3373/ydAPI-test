#include <unistd.h>
#include <vector>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sstream>
#include <algorithm>
#include <vector>

#include "../include/502/ydApi.h"
#include "../include/502/ydUtil.h"
#include "../include/502/ydError.h"

class MyYDListener: public YDListener
{
private:
        YDExtendedApi *m_pApi;
        const char *m_username,*m_password;
        const YDInstrument *m_pInstrument;
        std::vector<int> m_connectionIDs;

public:
        MyYDListener(YDExtendedApi *pApi,const char *username,const char *password)
        {
                m_pApi=pApi;
                m_username=username;
                m_password=password;
	}

    void reportReverseConnectionPriority()
{
    const YDExchange *pExchange = m_pApi->getExchange(0);
    if (pExchange == NULL)
    {
        printf("can not get exchange 0\n");
        return;
    }

    if (m_connectionIDs.empty())
    {
        printf("no exchange connection information received\n");
        return;
    }

    // 去重
    std::sort(m_connectionIDs.begin(), m_connectionIDs.end());
    m_connectionIDs.erase(
        std::unique(
            m_connectionIDs.begin(),
            m_connectionIDs.end()),
        m_connectionIDs.end());

    // 按席位编号从大到小排序
    std::sort(
        m_connectionIDs.begin(),
        m_connectionIDs.end(),
        [](int lhs, int rhs)
        {
            return lhs > rhs;
        });

    // 每个席位占4 bit，unsigned long long 最多容纳16个席位
    if (m_connectionIDs.size() > 16)
    {
        printf(
            "too many connections: %zu, maximum is 16\n",
            m_connectionIDs.size());
        return;
    }

    unsigned long long connectionList = 0;

    printf("connection priority: ");

    for (size_t i = 0; i < m_connectionIDs.size(); ++i)
    {
        const int connectionID = m_connectionIDs[i];

        if (connectionID < 0 || connectionID > 15)
        {
            printf(
                "invalid connection ID: %d, valid range is 0-15\n",
                connectionID);
            return;
        }

        if (i != 0)
        {
            printf(" -> ");
        }

        printf("%d", connectionID);

        // i=0 放在最低4 bit，优先级最高
        connectionList |=
            static_cast<unsigned long long>(connectionID)
            << (i * 4);
    }

    printf("\nconnectionList=0x%llX\n", connectionList);

    const int requestID = 1001;

    const bool sent = m_pApi->selectConnections(
        pExchange,
        connectionList,
        requestID);

    printf(
        "selectConnections request: %s, requestID=%d\n",
        sent ? "sent" : "failed",
        requestID);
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
	
		reportReverseConnectionPriority();

				
	}


	virtual void notifyResponse(int errorNo,int requestType,int requestID)
	{
		printf("Error Number: %d, Request Type: %d, Request ID: %d\n", errorNo, requestType, requestID);
	}



    virtual void notifyExchangeConnectionInfo(
        const YDExchangeConnectionInfo *pExchangeConnectionInfo)
{
    if (pExchangeConnectionInfo == NULL)
    {
        return;
    }

    const int connectionID = pExchangeConnectionInfo->ConnectionID;

    // 避免重复记录同一个席位
    if (std::find(
            m_connectionIDs.begin(),
            m_connectionIDs.end(),
            connectionID) == m_connectionIDs.end())
    {
        m_connectionIDs.push_back(connectionID);
    }

    printf(
        "received exchange connection: ConnectionID=%d\n",
        connectionID);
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