#include <unistd.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sstream>

#include "../include/500/ydApi.h"
#include "../include/500/ydUtil.h"
#include "../include/500/ydError.h"

constexpr int kOrderGroup = 100;
constexpr int kDefaultVolume = 1000;
constexpr int kLargeVolume = 2000;
constexpr char kStockBuyInstrumentId[] = "600001.SH";
constexpr char kStockSellInstrumentId[] = "600000.SH";
constexpr char kBondInstrumentId[] = "110002.SH";
constexpr char kRepoInstrumentId[] = "204001.SH";

class MyYDListener: public YDListener
{
private:
        YDExtendedApi *m_pApi;
        const char *m_username,*m_password;
        const YDInstrument *m_pInstrument;
        const YDInstrument *ydInstrument;
        const YDExchange *ydExchange;
        const YDAccount *myAccount;
		int tmp_order_ref;

        void placeOrder(const YDInstrument* instr, int dir,
                        int offset, double price, int volume, int orderRef)
        {
                YDInputOrder inputOrder;
                memset(&inputOrder, 0, sizeof(inputOrder));
                inputOrder.YDOrderFlag = YD_YOF_Normal;
                inputOrder.OrderType = YD_ODT_Limit;
                inputOrder.Direction = dir;
                inputOrder.OffsetFlag = offset;
                inputOrder.HedgeFlag = YD_HF_Speculation;
                inputOrder.Price = price;
                inputOrder.OrderVolume = volume;
                inputOrder.OrderRef = orderRef;
                inputOrder.OrderGroupID = kOrderGroup;
                printf("Inserting order: InstrumentID=%s, Price=%.3f, Volume=%d\n",
                       instr->InstrumentID, price, volume);
                m_pApi->insertOrder(&inputOrder, instr);
        }

		void cancelOrder(int orderRef)
		{
			YDCancelOrder cancelOrder;
			memset(&cancelOrder, 0, sizeof(cancelOrder));
			cancelOrder.OrderRef = orderRef;
                        cancelOrder.OrderGroupID = kOrderGroup;
			const YDExchange *m_pExchange = m_pApi->getExchange(0);
			printf("Canceling order: OrderRef=%d\n", orderRef);
			m_pApi->cancelOrder(&cancelOrder, m_pExchange);
		}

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
	    printf("finish caught up.\n");

		printf("Holding data:");
		YDExtendedHoldingFilter filter;
		memset(&filter, 0, sizeof(YDExtendedHoldingFilter));

	    int count = m_pApi->findExtendedHoldings(&filter, 0, nullptr);
		printf("Found %d positions\n", count);

		const YDExtendedHolding *positions[count];
		m_pApi->findExtendedHoldings(&filter, count, positions);
		for (int i = 0; i < count; ++i)
		{
			const YDExtendedHolding *holding = positions[i];
			printf("Index %d: AccountRef=%d, InstrumentID=%s, TotalHolding=%d, MaxSellVolume=%d\n",
				i, 
				holding->m_pAccountInstrumentInfo->m_pAccount->AccountRef,
				holding->m_pAccountInstrumentInfo->m_pInstrument->InstrumentID,
				holding->TotalHolding.Holding,
				m_pApi->getMaxSellVolume(holding)
			);
		}

		printf("Risk data:");
		for(int i = 0; i < m_pApi->getGeneralRiskParamCount(); i++) {
			const YDGeneralRiskParam *param = m_pApi->getGeneralRiskParam(i);
			printf("Index %d: Type=%d, AccountRef=%d, ExtendedRef=%d, IntValue1=%d\n",
				i, 
				param->GeneralRiskParamType, 
				param->AccountRef, 
				param->ExtendedRef, 
				param->IntValue1);
			}
		
		const char *clientInfo = "my custom client info";
		int loginOption = 49;

		m_pApi->setRelayContext1(clientInfo, loginOption);
        
                // 股票 买入 成交
                m_pInstrument = m_pApi->getInstrumentByID(kStockBuyInstrumentId);
                placeOrder(m_pInstrument, YD_D_Buy, YD_OF_Open,
                                        m_pInstrument->m_pMarketData->LowerLimitPrice,
                                        kDefaultVolume, m_pApi->getNextOrderRef(kOrderGroup));

                // 股票 卖出 成交
                m_pInstrument = m_pApi->getInstrumentByID(kStockSellInstrumentId);
                placeOrder(m_pInstrument, YD_D_Sell, YD_OF_Close,
                                        m_pInstrument->m_pMarketData->UpperLimitPrice,
                                        kDefaultVolume, m_pApi->getNextOrderRef(kOrderGroup));

                // 股票 委托并撤单 之后改成部成部撤
                m_pInstrument = m_pApi->getInstrumentByID(kStockSellInstrumentId);

                tmp_order_ref = m_pApi->getNextOrderRef(kOrderGroup);
                placeOrder(m_pInstrument, YD_D_Buy, YD_OF_Open,
                                        m_pInstrument->m_pMarketData->LowerLimitPrice,
                                        kLargeVolume, tmp_order_ref);
                sleep(1);
                cancelOrder(tmp_order_ref);

        // 国债 买入 成交
                m_pInstrument = m_pApi->getInstrumentByID(kBondInstrumentId);
                placeOrder(m_pInstrument, YD_D_Buy, YD_OF_Open,
                                m_pInstrument->m_pMarketData->PreSettlementPrice,
                                        kDefaultVolume, m_pApi->getNextOrderRef(kOrderGroup));

                // 国债 卖出 成交
                sleep(1);
                m_pInstrument = m_pApi->getInstrumentByID(kBondInstrumentId);
                placeOrder(m_pInstrument, YD_D_Sell, YD_OF_Close,
                                m_pInstrument->m_pMarketData->PreSettlementPrice,
                                        kDefaultVolume, m_pApi->getNextOrderRef(kOrderGroup));



                // 质押式逆回购
                m_pInstrument = m_pApi->getInstrumentByID(kRepoInstrumentId);
                placeOrder(m_pInstrument, YD_D_Sell, YD_OF_Open,
                                m_pInstrument->m_pMarketData->PreSettlementPrice,
                                        kDefaultVolume, m_pApi->getNextOrderRef(kOrderGroup));

		// ETF申赎

				
	}

	virtual void notifyCombPosition(const YDCombPosition *pCombPosition,const YDCombPositionDef *pCombPositionDef,const YDAccount *pAccount)
	{
                printf("notifyCombPosition_YDCombPosition: AccountRef=%i, CombPositionRef=%d, CombPositionDetailID=%d, Position=%d\n",
                        pCombPosition->AccountRef,
                        pCombPosition->CombPositionRef,
                        pCombPosition->CombPositionDetailID,
                        pCombPosition->Position);
        }

	virtual void notifyCombPositionOrder(const YDOrder *pOrder,const YDCombPositionDef *pCombPositionDef,const YDAccount *pAccount)
	{
		printf("Comb Position Order: OrderRef=%d, CombPositionID=%d, CombPositionID=%s, Volume=%d\n",
			pOrder->OrderRef, pOrder->CombPositionDetailID, pCombPositionDef->CombPositionID, pOrder->OrderVolume);
	}

	virtual void notifyResponse(int errorNo, int requestType)
	{
		printf("Error Number: %d, Request Type: %d\n", errorNo, requestType);
	}
	void notifyChangePassword(int errorNo)
	{
		printf("Password changed, Error number: %d\n", errorNo);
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
				<< "LongOrderSysID: " << pOrder->LongOrderSysID << ", "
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

            printf("%s\n", oss.str().c_str());
		}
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