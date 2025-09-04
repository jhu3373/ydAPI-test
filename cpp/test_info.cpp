#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

#include "../include/500/ydApi.h"
#include "../include/500/ydError.h"
#include <string.h>
#include <filesystem>
#include <vector>

class MyYDListener: public YDListener
{
private:
	YDExtendedApi *m_pApi;
	const char *m_username,*m_password;
	const YDInstrument *m_pInstrument;
	const YDExtendedHolding *m_pExtendedHolding;
	YDLongOrderSysID last_order_sys_id;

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
	virtual void notifyCaughtUp(void)
	{
		printf("Caught up.\n\n");
		
		
		YDExtendedPositionFilter filter;
		memset(&filter, 0, sizeof(YDExtendedPositionFilter));
		filter.PositionDate = -1;
		filter.PositionDirection = -1;
		filter.HedgeFlag = -1;

		int count = m_pApi->findExtendedPositions(&filter, 0, nullptr);
		printf("Found %d positions\n", count);

		const YDExtendedPosition *positions[count];
		m_pApi->findExtendedPositions(&filter, count, positions);
		for (int i = 0; i < count; ++i)
		{
			const YDExtendedPosition *position = positions[i];
			printf("InstrumentID: %s\n", position->getInstrument()->InstrumentID);
			printf("Position %d:\n", i + 1);
			printf("  PositionDate: %d\n", position->PositionDate);
			printf("  PositionDirection: %d\n", position->PositionDirection);
			printf("  HedgeFlag: %d\n", position->HedgeFlag);
			printf("  Position: %d\n", position->Position);
			printf("  Margin: %.2f\n", position->Margin);
			printf("  PositionProfit: %.2f\n", position->PositionProfit);
			printf("  CloseProfit: %.2f\n", position->CloseProfit);
			printf("  TotalOpenPrice: %.2f\n", position->TotalOpenPrice);
			printf("\n");
		}


		// if (my_postion == NULL)
		// {
		// 	printf("No position found.\n");
		// }
		// else
		// {
		// 	printf("Position: %d\n", my_postion->Position);
		// 	printf("Open Price: %.2f\n", my_postion->getOpenPrice());
		// 	printf("Margin: %.2f\n", my_postion->Margin);
		// 	printf("Position Profit: %.2f\n", my_postion->PositionProfit);
		// 	printf("Close Profit: %.2f\n", my_postion->CloseProfit);
		// 	printf("Total Open Price: %.2f\n", my_postion->TotalOpenPrice);
		// }
		//printf("PositionDate: %d\n", my_postion->PositionDate);
		//printf(my_postion->Position > 0 ? "Position: %d\n" : "No position.\n", my_postion->Position);
	}
	
	// virtual void notifyExchangeConnectionInfo(const YDExchangeConnectionInfo *pExchangeConnectionInfo)
	// {
	// 	printf("notifyExchangeConnectionInfo\n");
	// 	printf("ExchangeRef=%d, ConnectionID=%d, ConnectionStatus=%d\n",pExchangeConnectionInfo->ExchangeRef,pExchangeConnectionInfo->ConnectionID,pExchangeConnectionInfo->ConnectionStatus);
	// 	printf("Info=%s\n",pExchangeConnectionInfo->Info);
	// 	printf("InsertFlowControl=%s\n",pExchangeConnectionInfo->InsertFlowControl);
	// 	printf("CancelFlowControl=%s\n",pExchangeConnectionInfo->CancelFlowControl);
	// 	printf("MaxOnRouteRequests=%d\n",pExchangeConnectionInfo->MaxOnRouteRequests);
	// 	printf("SystemUse1=%d\n",pExchangeConnectionInfo->SystemUse1);
	// 	printf("SystemUse2=%d\n",pExchangeConnectionInfo->SystemUse2);
	// 	printf("SystemUse3=%d\n",pExchangeConnectionInfo->SystemUse3);
	// 	printf("SystemUse4=%d\n",pExchangeConnectionInfo->SystemUse4);
	// 	printf("SystemUse5=%d\n",pExchangeConnectionInfo->SystemUse5);
	// }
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
    std::filesystem::path configPath = "../config/";
	std::vector<std::filesystem::directory_entry> configFiles;
	for (const auto& entry : std::filesystem::directory_iterator(configPath))
	{
		if (entry.is_regular_file())
		{
			configFiles.push_back(entry);
		}
	}

        printf("Available configuration files:\n");
        for (size_t i = 0; i < configFiles.size(); ++i)
        {
                printf("%zu: %s\n", i + 1, configFiles[i].path().filename().string().c_str());
        }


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