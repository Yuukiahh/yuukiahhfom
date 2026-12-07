//+------------------------------------------------------------------+
//|                                                    sample_ea.mq5 |
//|  Tiny straddle EA used only to prove that the g++ test harness   |
//|  works. Written in the C++-compatible subset of MQL5.            |
//+------------------------------------------------------------------+
#property copyright "harness sample"
#property version   "1.00"
#property description "input double NotAnInput = 1; // inside a string, must not be rewritten"

input group "=== Straddle ==="
input double InpLots           = 0.10;      // Lot size
input int    InpDistancePoints = 100;       // Distance of both stops from the market (points)
input int    InpSLPoints       = 100;       // Stop-loss distance (points)
input ulong  InpMagic          = 777001;    // Magic number
sinput string InpComment       = "sample";  // Order comment
input group "=== Misc ==="
input bool   InpUseTimer       = true;      // Run a 1-second timer
input bool   InpFailInit       = false;     // Make OnInit fail (lifecycle test)

/* a block comment that mentions
   #property strict
   input int NotAnInputEither = 5;
   double not_an_array[];
*/

//--- state (inspected by selftest.cpp)
int    g_init_calls    = 0;
int    g_deinit_calls  = 0;
int    g_deinit_reason = -1;
int    g_ticks         = 0;
int    g_timer_calls   = 0;
int    g_tx_calls      = 0;
int    g_depth         = 0;       // handler nesting depth
bool   g_reentrant     = false;   // set if a handler ever ran inside another one
bool   g_remove_now    = false;   // test hook: call ExpertRemove() on the next tick
string g_events[];                // dynamic array -> MqlArray<string>
double g_fill_prices[];           // dynamic array -> MqlArray<double>
int    g_fixed[4];                // fixed-size array stays a C array

struct SSampleStats
  {
   int               deals;
   double            volumes[];   // dynamic array member
  };
SSampleStats g_stats;

//+------------------------------------------------------------------+
//| helpers                                                          |
//+------------------------------------------------------------------+
void LogEvent(const string text)
  {
   int n=ArraySize(g_events);
   ArrayResize(g_events,n+1);
   g_events[n]=text;
  }

double SumArray(const double &values[])
  {
   double sum=0.0;
   for(int i=0; i<ArraySize(values); i++)
      sum+=values[i];
   return(sum);
  }

void AppendValue(double &values[],const double value)
  {
   int n=ArraySize(values);
   ArrayResize(values,n+1);
   values[n]=value;
  }

int CountMyPendings()
  {
   int count=0;
   for(int i=OrdersTotal()-1; i>=0; i--)
     {
      ulong ticket=OrderGetTicket(i);
      if(ticket==0)
         continue;
      if(OrderGetString(ORDER_SYMBOL)!=_Symbol)
         continue;
      if((ulong)OrderGetInteger(ORDER_MAGIC)!=InpMagic)
         continue;
      count++;
     }
   return(count);
  }

int CountMyPositions()
  {
   int count=0;
   for(int i=PositionsTotal()-1; i>=0; i--)
     {
      ulong ticket=PositionGetTicket(i);
      if(ticket==0)
         continue;
      if(PositionGetString(POSITION_SYMBOL)==_Symbol && (ulong)PositionGetInteger(POSITION_MAGIC)==InpMagic)
         count++;
     }
   return(count);
  }

bool PlaceStop(const ENUM_ORDER_TYPE type,const double price,const double sl)
  {
   MqlTradeRequest request;
   MqlTradeResult  result;
   ZeroMemory(request);
   ZeroMemory(result);
   request.action      =TRADE_ACTION_PENDING;
   request.symbol      =_Symbol;
   request.magic       =InpMagic;
   request.type        =type;
   request.volume      =InpLots;
   request.price       =NormalizeDouble(price,_Digits);
   request.sl          =NormalizeDouble(sl,_Digits);
   request.type_filling=ORDER_FILLING_RETURN;
   request.type_time   =ORDER_TIME_GTC;
   request.comment     =InpComment;
   if(!OrderSend(request,result))
     {
      Print(__FUNCTION__,": OrderSend failed, retcode=",result.retcode);
      return(false);
     }
   static int placed=0;
   placed++;
   LogEvent(StringFormat("placed:%s:%I64u",(type==ORDER_TYPE_BUY_STOP ? "buy" : "sell"),result.order));
   return(true);
  }

void RemoveMyPendings()
  {
   ulong tickets[];
   for(int i=OrdersTotal()-1; i>=0; i--)
     {
      ulong ticket=OrderGetTicket(i);
      if(ticket!=0 && (ulong)OrderGetInteger(ORDER_MAGIC)==InpMagic)
        {
         int n=ArraySize(tickets);
         ArrayResize(tickets,n+1);
         tickets[n]=ticket;
        }
     }
   for(int k=0; k<ArraySize(tickets); k++)
     {
      MqlTradeRequest request={};
      MqlTradeResult  result={};
      request.action=TRADE_ACTION_REMOVE;
      request.order =tickets[k];
      if(OrderSend(request,result))
         LogEvent("removed:"+IntegerToString((long)tickets[k]));
     }
  }

//+------------------------------------------------------------------+
//| Expert initialization function                                   |
//+------------------------------------------------------------------+
int OnInit()
  {
   g_init_calls++;
   ArrayFree(g_events);
   ArrayFree(g_fill_prices);
   ArrayInitialize(g_fixed,0);
   g_stats.deals=0;
   ArrayFree(g_stats.volumes);
   g_ticks=0;
   g_timer_calls=0;
   g_tx_calls=0;
   g_depth=0;
   g_reentrant=false;
   g_remove_now=false;
   if(InpFailInit || InpLots<=0.0)
      return(INIT_PARAMETERS_INCORRECT);
   if(InpUseTimer)
      EventSetTimer(1);
   Comment("sample EA on ",_Symbol);
   return(INIT_SUCCEEDED);
  }

//+------------------------------------------------------------------+
//| Expert deinitialization function                                 |
//+------------------------------------------------------------------+
void OnDeinit(const int reason)
  {
   g_deinit_calls++;
   g_deinit_reason=reason;
   EventKillTimer();
   Comment("");
  }

//+------------------------------------------------------------------+
//| Expert tick function                                             |
//+------------------------------------------------------------------+
void OnTick()
  {
   g_depth++;
   if(g_depth>1)
      g_reentrant=true;
   g_ticks++;
   LogEvent("tick:begin");
   if(g_remove_now)
     {
      g_remove_now=false;
      ExpertRemove();
     }
   else if(CountMyPendings()==0 && CountMyPositions()==0)
     {
      MqlTick tick;
      if(SymbolInfoTick(_Symbol,tick))
        {
         double dist=InpDistancePoints*_Point;
         double sl  =InpSLPoints*_Point;
         PlaceStop(ORDER_TYPE_BUY_STOP,tick.ask+dist,tick.ask+dist-sl);
         PlaceStop(ORDER_TYPE_SELL_STOP,tick.bid-dist,tick.bid-dist+sl);
        }
     }
   LogEvent("tick:end");
   g_depth--;
  }

//+------------------------------------------------------------------+
//| Timer function                                                   |
//+------------------------------------------------------------------+
void OnTimer()
  {
   g_depth++;
   if(g_depth>1)
      g_reentrant=true;
   g_timer_calls++;
   g_depth--;
  }

//+------------------------------------------------------------------+
//| TradeTransaction function                                        |
//+------------------------------------------------------------------+
void OnTradeTransaction(const MqlTradeTransaction &trans,
                        const MqlTradeRequest &request,
                        const MqlTradeResult &result)
  {
   g_depth++;
   if(g_depth>1)
      g_reentrant=true;
   g_tx_calls++;
   LogEvent("tx:"+IntegerToString((int)trans.type));
   if(trans.type==TRADE_TRANSACTION_DEAL_ADD && HistoryDealSelect(trans.deal))
     {
      long entry=HistoryDealGetInteger(trans.deal,DEAL_ENTRY);
      long magic=HistoryDealGetInteger(trans.deal,DEAL_MAGIC);
      if(entry==DEAL_ENTRY_IN && (ulong)magic==InpMagic)
        {
         g_stats.deals++;
         AppendValue(g_stats.volumes,HistoryDealGetDouble(trans.deal,DEAL_VOLUME));
         AppendValue(g_fill_prices,HistoryDealGetDouble(trans.deal,DEAL_PRICE));
         RemoveMyPendings();   // one-cancels-other
        }
     }
   g_depth--;
  }
//+------------------------------------------------------------------+
