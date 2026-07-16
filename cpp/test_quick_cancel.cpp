#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

#include "../include/486/ydApi.h"
#include "../include/486/ydError.h"
#include <string.h>
#include <sstream>

//快速报撤单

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

		m_pInstrument=m_pApi->getInstrumentByID("IC2407");
		printf("InstrumentRef: %d\n", m_pInstrument->InstrumentRef);
		printf("ProductRef: %d\n", m_pInstrument->ProductRef);
		printf("ExchangeRef: %d\n", m_pInstrument->ExchangeRef);

		

		YDInputOrder inputOrder;
		memset(&inputOrder,0,sizeof(inputOrder));
		inputOrder.YDOrderFlag=YD_YOF_Normal;
		inputOrder.OrderType=YD_ODT_Limit;
		inputOrder.Direction=YD_D_Buy;
		inputOrder.OffsetFlag=YD_OF_Open;
		inputOrder.HedgeFlag=YD_HF_Speculation;
        
		inputOrder.Price=m_pInstrument->m_pMarketData->LowerLimitPrice;
		inputOrder.OrderVolume=m_pInstrument->QtyUnit;
		inputOrder.OrderRef=1;
		inputOrder.OrderGroupID=0;
		inputOrder.ConnectionSelectionType=YD_CS_Fixed;
		inputOrder.ConnectionID=0;

		m_pApi->insertOrder(&inputOrder, m_pInstrument);

		YDOrderFilter pFilter;
		memset(&pFilter,0,sizeof(YDOrderFilter));
		pFilter.StartTime=-1;
		pFilter.EndTime=-1;
		pFilter.YDOrderFlags=1<<YD_YOF_Normal;
		pFilter.pAccount=NULL;
		pFilter.pCombPositionDef=NULL;
		pFilter.pExchange=NULL;
		pFilter.pProduct=NULL;
		pFilter.pInstrument=NULL;

		YDQueryResult<YDExtendedOrder>* result = m_pApi->findOrders(&pFilter);

		for(int i=0; i < result->getCount();++i){
			const YDExtendedOrder* p = result->get(i);
			if(!p) continue;

			printf("[%d] OrderRef=%d InstrumentID=%s \n",
				i,
				p->OrderRef,
				p->m_pInstrument->InstrumentID);
		}


		
	}

	virtual void notifyGroupMaxOrderRef(const int groupMaxOrderRef[]) 
	{
        printf("groupMaxOrderRef: ");
        for (int i = 0; i<10; ++i)
                {
            printf("%d ", groupMaxOrderRef[i]);
        }
        printf("\n");
    }

	virtual void notifyFailedCancelOrder(const YDFailedCancelOrder *pFailedCancelOrder,const YDExchange *pExchange,const YDAccount *pAccount)
	{
		printf("Failed to cancel order\n");
		printf("OrderSysID: %lld\n", pFailedCancelOrder->LongOrderSysID);
		printf("ErrorNo: %d\n", pFailedCancelOrder->ErrorNo);
	}

	virtual void notifyOrder(const YDOrder *pOrder,const YDInstrument *pInstrument,const YDAccount *pAccount)
	{
		{
			std::ostringstream oss;
			oss << "Direction: " << static_cast<int>(pOrder->Direction) << ", "
				<< "OffsetFlag: " << static_cast<int>(pOrder->OffsetFlag) << ", "
				<< "HedgeFlag: " << static_cast<int>(pOrder->HedgeFlag) << ", "
				<< "ConnectionSelectionType: " << static_cast<int>(pOrder->ConnectionSelectionType) << ", "
			    << "Price: " << pOrder->Price << ", "
			    << "OrderVolume: " << pOrder->OrderVolume << ", "
				<< "OrderRef: " << pOrder->OrderRef << ", "
				<< "OrderType: " << static_cast<int>(pOrder->OrderType) << ", "
				<< "YDOrderFlag: " << static_cast<int>(pOrder->YDOrderFlag) << ", "
				<< "ConnectionID: " << static_cast<int>(pOrder->ConnectionID) << ", "
				<< "RealConnectionID: " << static_cast<int>(pOrder->RealConnectionID) << ", "
				<< "ErrorNo: " << pOrder->ErrorNo << ", "
				<< "ExchangeRef: " << pOrder->ExchangeRef << ", "
				<< "OrderSysID: " << pOrder->OrderSysID << ", "
				<< "OrderStatus: " << pOrder->OrderStatus << ", "
				<< "TradeVolume: " << pOrder->TradeVolume << ", "
				<< "InsertTime: " << pOrder->InsertTime << ", "
				<< "OrderLocalID: " << pOrder->OrderLocalID << ", "
				<< "OrderGroupID: " << static_cast<int>(pOrder->OrderGroupID) << ", "
				<< "GroupOrderRefControl: " << pOrder->GroupOrderRefControl << ", "
				<< "OrderTriggerType: " << pOrder->OrderTriggerType << ", "
				<< "ExchangeOrderAttribute: " << pOrder->ExchangeOrderAttribute << ", "
				<< "UserRef: " << pOrder->UserRef << ", "
				<< "InsertTimeStamp: " << pOrder->InsertTimeStamp << ", "
			    << "LongOrderSysID: " << pOrder->LongOrderSysID << ", "
				<< "CancelTimeStamp: " << pOrder->CancelTimeStamp << ", "
				<< "SessionID: " << pOrder->SessionID;
		
			// 一行打印
                        printf("%s\n", oss.str().c_str());
			last_order_sys_id = pOrder->LongOrderSysID;

			// cancelOrder by LongOrderSysID

			// YDCancelOrder cancelOrder;
			// memset(&cancelOrder,0,sizeof(cancelOrder));
			// printf("last_order_sys_id: %lld\n", last_order_sys_id);
			// cancelOrder.LongOrderSysID = last_order_sys_id;
			// cancelOrder.YDOrderFlag = YD_YOF_Normal;
			// cancelOrder.OrderGroupID = 0;
			// const YDExchange *m_pExchange;
			// m_pExchange=m_pApi->getExchangeByID("SSE");
			// m_pApi->cancelOrder(&cancelOrder, m_pExchange);
		}
	}

	// void notifyIDFromExchange(const YDIDFromExchange *pIDFromExchange,const YDExchange
	// 	*pExchange)
	// {
	// 	//printf("notifyIDFromExchange\n");
	// }
	// void showPosition(void)
	// {
	// 	// m_pInstrument=m_pApi->getInstrumentByID("600001.SH");
	// 	// m_pExtendedHolding = m_pApi->getExtendedHolding(m_pInstrument);
	// 	// std::cout << "=== 600001.SH ===" << std::endl;
	// 	// std::cout << "Account: " << m_pExtendedHolding->getAccount()->AccountID << std::endl;
	// 	// std::cout << "Instrument: " << m_pExtendedHolding->getInstrument()->InstrumentID << std::endl;
	// 	// std::cout << "Holding(YD_CHT_TodayTrading): " << m_pExtendedHolding->HoldingPiece[YD_CHT_TodayTrading].Holding << std::endl;
	// 	// std::cout << "TotalCost: " << m_pExtendedHolding->HoldingPiece[YD_CHT_TodayTrading].TotalCost << std::endl;
	// 	// std::cout << "AverageCost: " << m_pExtendedHolding->HoldingPiece[YD_CHT_TodayTrading].AverageCost() << std::endl;
	// 	// std::cout << "MaxPossibleHolding: " << m_pExtendedHolding->HoldingPiece[YD_CHT_TodayTrading].MaxPossibleHolding()<< std::endl;
	// 	// std::cout << "MaxPossibleSellVolume: " << m_pExtendedHolding->HoldingPiece[YD_CHT_TodayTrading].MaxPossibleSellVolume() << std::endl;
	// 	// std::cout << "MaxPossibleCost: " << m_pExtendedHolding->HoldingPiece[YD_CHT_TodayTrading].MaxPossibleCost() << std::endl;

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

// 	while (true) // 无限循环
//     {
//         std::this_thread::sleep_for(std::chrono::seconds(10)); // 等待 10 秒
//         pListener->showPosition(); // 调用 showPosition()
//     }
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