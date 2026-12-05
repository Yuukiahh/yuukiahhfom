//+------------------------------------------------------------------+
//|                                             BTC_TrailScalper.mq5 |
//|  Bitcoin-Scalper fuer MetaTrader 5                               |
//|                                                                  |
//|  - handelt rund um die Uhr (Krypto ist 24/7 offen)               |
//|  - Einstieg: Ausbruch aus den letzten M1-Kerzen in Trendrichtung |
//|  - Stop-Loss zieht nach, sobald der Trade im Gewinn ist          |
//|  - Lot startet bei 0.01 und waechst mit dem Kontostand           |
//|                                                                  |
//|  KEIN Gewinn garantiert. Zuerst auf einem Demo-Konto testen.     |
//+------------------------------------------------------------------+
#property copyright   "BTC Trail Scalper - personal use"
#property version     "1.00"
#property description "Bitcoin-Scalper: M1-Ausbruch in Trendrichtung, nachgezogener Stop-Loss,"
#property description "Lot waechst mit dem Kontostand (pro x EUR/USD Kontostand 0.01 Lot)."
#property description "Kein Gewinn garantiert - zuerst auf Demo testen."

#include <Trade\Trade.mqh>

//--- inputs (comments are shown in MT5 and must stay below 63 characters)
input group "=== Lotgroesse ==="
input double InpStartLot        = 0.01;   // Start-Lot
input double InpEquityPerStep   = 50.0;   // Pro so viel Kontostand +1 Lot-Schritt
input double InpMaxLot          = 1.00;   // Maximale Lotgroesse
input double InpMaxRiskPercent  = 10.0;   // Max. Verlust pro Trade in % (Sicherung)

input group "=== Einstieg ==="
input int    InpBreakoutBars    = 10;     // Ausbruch ueber Hoch/Tief der letzten x M1-Kerzen
input int    InpTrendEma        = 50;     // Trend-EMA auf M5 (0 = aus)
input int    InpAtrPeriod       = 14;     // ATR-Periode (M1)
input double InpMaxSpreadToAtr  = 0.5;    // Max. Spread als Anteil der ATR
input int    InpCooldownBars    = 1;      // Pause nach einem Trade (M1-Kerzen)

input group "=== Stop-Loss / Take-Profit ==="
input double InpSlAtr           = 1.5;    // Stop-Loss = x mal ATR
input double InpTpAtr           = 0.0;    // Take-Profit = x mal ATR (0 = aus, nur Trailing)
input double InpBreakEvenAtr    = 0.5;    // Stop auf Einstand ab x ATR Gewinn
input double InpTrailStartAtr   = 0.8;    // Trailing startet ab x ATR Gewinn
input double InpTrailDistAtr    = 0.8;    // Trailing-Abstand = x mal ATR
input int    InpMaxHoldMin      = 60;     // Trade spaetestens nach x Minuten schliessen (0 = aus)

input group "=== Schutz ==="
input double InpDailyLossPercent = 20.0;  // Tagesverlust-Limit in % (0 = aus)
input double InpMinEquity        = 10.0;  // Unter diesem Kontostand nicht mehr handeln
input bool   InpAllowRealAccount = true;  // Auf Echtgeld-Konto handeln erlauben
input long   InpMagic            = 8802401; // Magic Number

//--- globals
CTrade   g_trade;
int      g_hATR = INVALID_HANDLE;
int      g_hEMA = INVALID_HANDLE;
datetime g_lastBar = 0;
datetime g_lastExitBar = 0;
double   g_dayStartEq = 0.0;
int      g_dayKey = 0;
bool     g_dayLocked = false;
string   g_reason = "";
int      g_tradesToday = 0;
double   g_lastLot = 0.0;

//+------------------------------------------------------------------+
//| helpers                                                          |
//+------------------------------------------------------------------+
string GVName(const string key)
  {
   return("BTS_" + IntegerToString(AccountInfoInteger(ACCOUNT_LOGIN)) + "_" + IntegerToString(InpMagic) + "_" + key);
  }

double NormPrice(const double p)
  {
   double ts = SymbolInfoDouble(_Symbol, SYMBOL_TRADE_TICK_SIZE);
   if(ts <= 0.0)
      ts = _Point;
   return(NormalizeDouble(MathRound(p / ts) * ts, _Digits));
  }

double NormLot(double lots)
  {
   double step = SymbolInfoDouble(_Symbol, SYMBOL_VOLUME_STEP);
   double vmin = SymbolInfoDouble(_Symbol, SYMBOL_VOLUME_MIN);
   double vmax = SymbolInfoDouble(_Symbol, SYMBOL_VOLUME_MAX);
   if(step <= 0.0)
      step = 0.01;
   lots = MathFloor(lots / step + 1e-9) * step;
   lots = MathMin(lots, MathMin(vmax, InpMaxLot));
   if(lots < vmin - 1e-9)
      return(0.0);
   return(NormalizeDouble(lots, 2));
  }

double MinStopDist()
  {
   long lvl = SymbolInfoInteger(_Symbol, SYMBOL_TRADE_STOPS_LEVEL);
   long frz = SymbolInfoInteger(_Symbol, SYMBOL_TRADE_FREEZE_LEVEL);
   return((double)MathMax(lvl, frz) * _Point + 2.0 * SymbolInfoDouble(_Symbol, SYMBOL_TRADE_TICK_SIZE));
  }

bool GetAtr(double &atr)
  {
   double a[];
   if(CopyBuffer(g_hATR, 0, 1, 1, a) != 1)
      return(false);
   atr = a[0];
   return(atr > 0.0);
  }

// loss in account currency for 1.0 lot over the distance dist
double LossPerLot(const int dir, const double entry, const double dist)
  {
   double pl = 0.0;
   ENUM_ORDER_TYPE type = (dir > 0) ? ORDER_TYPE_BUY : ORDER_TYPE_SELL;
   double exitP = (dir > 0) ? entry - dist : entry + dist;
   if(!OrderCalcProfit(type, _Symbol, 1.0, entry, exitP, pl))
      return(0.0);
   return(MathAbs(pl));
  }

bool HasPosition(ulong &ticket)
  {
   ticket = 0;
   for(int i = PositionsTotal() - 1; i >= 0; i--)
     {
      ulong t = PositionGetTicket(i);
      if(t == 0)
         continue;
      if(PositionGetString(POSITION_SYMBOL) == _Symbol && PositionGetInteger(POSITION_MAGIC) == InpMagic)
        {
         ticket = t;
         return(true);
        }
     }
   return(false);
  }

bool TradingAllowed()
  {
   if(TerminalInfoInteger(TERMINAL_TRADE_ALLOWED) == 0 || MQLInfoInteger(MQL_TRADE_ALLOWED) == 0)
     {
      g_reason = "Algo Trading ist aus (Knopf oben gruen schalten)";
      return(false);
     }
   if(AccountInfoInteger(ACCOUNT_TRADE_EXPERT) == 0 || AccountInfoInteger(ACCOUNT_TRADE_ALLOWED) == 0)
     {
      g_reason = "Konto erlaubt keinen Algo-Handel";
      return(false);
     }
   if((ENUM_SYMBOL_TRADE_MODE)SymbolInfoInteger(_Symbol, SYMBOL_TRADE_MODE) != SYMBOL_TRADE_MODE_FULL)
     {
      g_reason = "Symbol ist gerade nicht handelbar";
      return(false);
     }
   bool demo = (AccountInfoInteger(ACCOUNT_TRADE_MODE) == ACCOUNT_TRADE_MODE_DEMO);
   if(!demo && !InpAllowRealAccount)
     {
      g_reason = "Echtgeld nicht erlaubt (Einstellung)";
      return(false);
     }
   return(true);
  }

//+------------------------------------------------------------------+
//| day limit                                                        |
//+------------------------------------------------------------------+
void UpdateDay()
  {
   MqlDateTime d;
   TimeToStruct(TimeCurrent(), d);
   int key = d.year * 10000 + d.mon * 100 + d.day;
   double eq = AccountInfoDouble(ACCOUNT_EQUITY);
   if(key != g_dayKey)
     {
      g_dayKey = key;
      if(GlobalVariableCheck(GVName("day")) && (int)GlobalVariableGet(GVName("day")) == key &&
         GlobalVariableCheck(GVName("dayEq")))
        {
         g_dayStartEq  = GlobalVariableGet(GVName("dayEq"));
         g_tradesToday = GlobalVariableCheck(GVName("trades")) ? (int)GlobalVariableGet(GVName("trades")) : 0;
        }
      else
        {
         g_dayStartEq  = eq;
         g_tradesToday = 0;
         GlobalVariableSet(GVName("day"), (double)key);
         GlobalVariableSet(GVName("dayEq"), eq);
         GlobalVariableSet(GVName("trades"), 0.0);
        }
      g_dayLocked = false;
     }
   // the lock is always recomputed from the current settings
   g_dayLocked = (InpDailyLossPercent > 0.0 && g_dayStartEq > 0.0 &&
                  eq <= g_dayStartEq * (1.0 - InpDailyLossPercent / 100.0));
  }

//+------------------------------------------------------------------+
//| lot size: start lot per InpEquityPerStep of equity               |
//+------------------------------------------------------------------+
double CalcLot(const int dir, const double entry, const double slDist)
  {
   double eq = AccountInfoDouble(ACCOUNT_EQUITY);
   double steps = (InpEquityPerStep > 0.0) ? MathFloor(eq / InpEquityPerStep) : 1.0;
   if(steps < 1.0)
      steps = 1.0;
   double lots = NormLot(InpStartLot * steps);
   if(lots <= 0.0)
     {
      g_reason = "Start-Lot kleiner als Mindest-Lot des Brokers";
      return(0.0);
     }
   // safety: the loss at the stop must stay below InpMaxRiskPercent of the equity
   double lpl = LossPerLot(dir, entry, slDist);
   if(lpl > 0.0 && InpMaxRiskPercent > 0.0)
     {
      double maxLots = eq * InpMaxRiskPercent / 100.0 / lpl;
      if(lots > maxLots)
        {
         lots = NormLot(maxLots);
         if(lots <= 0.0)
           {
            g_reason = StringFormat("Mindest-Lot wuerde mehr als %.0f%% riskieren (Stop zu weit)", InpMaxRiskPercent);
            return(0.0);
           }
        }
     }
   // margin: use at most 90 % of the free margin
   double margin = 0.0;
   ENUM_ORDER_TYPE type = (dir > 0) ? ORDER_TYPE_BUY : ORDER_TYPE_SELL;
   double freeM = AccountInfoDouble(ACCOUNT_MARGIN_FREE);
   while(lots > 0.0 && OrderCalcMargin(type, _Symbol, lots, entry, margin) && margin > 0.9 * freeM)
     {
      double step = SymbolInfoDouble(_Symbol, SYMBOL_VOLUME_STEP);
      lots = NormLot(lots - (step > 0.0 ? step : 0.01));
     }
   if(lots <= 0.0)
     {
      g_reason = "Zu wenig Margin fuer das Mindest-Lot (Hebel zu klein / Konto zu klein)";
      return(0.0);
     }
   return(lots);
  }

//+------------------------------------------------------------------+
//| position management: break-even, trailing, time stop             |
//+------------------------------------------------------------------+
void ManagePosition(const ulong ticket, const double atr)
  {
   if(!PositionSelectByTicket(ticket))
      return;
   long   type  = PositionGetInteger(POSITION_TYPE);
   double open  = PositionGetDouble(POSITION_PRICE_OPEN);
   double sl    = PositionGetDouble(POSITION_SL);
   double tp    = PositionGetDouble(POSITION_TP);
   datetime opened = (datetime)PositionGetInteger(POSITION_TIME);
   MqlTick t;
   if(!SymbolInfoTick(_Symbol, t))
      return;

   // time stop
   if(InpMaxHoldMin > 0 && TimeCurrent() - opened >= InpMaxHoldMin * 60)
     {
      if(g_trade.PositionClose(ticket))
         PrintFormat("BTC Scalper: Trade nach %d Minuten geschlossen.", InpMaxHoldMin);
      return;
     }

   double minD = MinStopDist();
   double newSl = sl;
   if(type == POSITION_TYPE_BUY)
     {
      double profit = t.bid - open;
      if(InpBreakEvenAtr > 0.0 && profit >= InpBreakEvenAtr * atr && (sl < open || sl == 0.0))
         newSl = open + 2.0 * SymbolInfoDouble(_Symbol, SYMBOL_TRADE_TICK_SIZE);
      if(InpTrailStartAtr > 0.0 && profit >= InpTrailStartAtr * atr)
         newSl = MathMax(newSl, t.bid - InpTrailDistAtr * atr);
      if(newSl > 0.0)
         newSl = NormPrice(MathMin(newSl, t.bid - minD));
      if(newSl > 0.0 && newSl > sl + SymbolInfoDouble(_Symbol, SYMBOL_TRADE_TICK_SIZE))
         g_trade.PositionModify(ticket, newSl, tp);
     }
   else
     {
      double profit = open - t.ask;
      if(InpBreakEvenAtr > 0.0 && profit >= InpBreakEvenAtr * atr && (sl > open || sl == 0.0))
         newSl = open - 2.0 * SymbolInfoDouble(_Symbol, SYMBOL_TRADE_TICK_SIZE);
      if(InpTrailStartAtr > 0.0 && profit >= InpTrailStartAtr * atr)
         newSl = (newSl > 0.0) ? MathMin(newSl, t.ask + InpTrailDistAtr * atr) : t.ask + InpTrailDistAtr * atr;
      if(newSl > 0.0)
         newSl = NormPrice(MathMax(newSl, t.ask + minD));
      if(newSl > 0.0 && (sl == 0.0 || newSl < sl - SymbolInfoDouble(_Symbol, SYMBOL_TRADE_TICK_SIZE)))
         g_trade.PositionModify(ticket, newSl, tp);
     }
  }

//+------------------------------------------------------------------+
//| entry signal on a new M1 bar                                     |
//+------------------------------------------------------------------+
int Signal(const double atr)
  {
   int n = MathMax(2, InpBreakoutBars);
   double hi[], lo[], cl[];
   if(CopyHigh(_Symbol, PERIOD_M1, 2, n, hi) != n || CopyLow(_Symbol, PERIOD_M1, 2, n, lo) != n ||
      CopyClose(_Symbol, PERIOD_M1, 1, 1, cl) != 1)
      return(0);
   double hh = hi[ArrayMaximum(hi)];
   double ll = lo[ArrayMinimum(lo)];
   int dir = 0;
   if(cl[0] > hh)
      dir = 1;
   else
      if(cl[0] < ll)
         dir = -1;
   if(dir == 0)
      return(0);
   if(InpTrendEma > 0)
     {
      double e[], c5[];
      if(CopyBuffer(g_hEMA, 0, 1, 1, e) != 1 || CopyClose(_Symbol, PERIOD_M5, 1, 1, c5) != 1)
         return(0);
      if(dir > 0 && c5[0] < e[0])
         return(0);
      if(dir < 0 && c5[0] > e[0])
         return(0);
     }
   return(dir);
  }

void TryEntry(const double atr)
  {
   MqlTick t;
   if(!SymbolInfoTick(_Symbol, t))
      return;
   double spread = t.ask - t.bid;
   if(spread > InpMaxSpreadToAtr * atr)
     {
      g_reason = StringFormat("Spread zu hoch (%.2f > %.2f)", spread, InpMaxSpreadToAtr * atr);
      return;
     }
   int dir = Signal(atr);
   if(dir == 0)
     {
      g_reason = "wartet auf Ausbruch";
      return;
     }
   double entry = (dir > 0) ? t.ask : t.bid;
   double slDist = MathMax(InpSlAtr * atr, MinStopDist() + spread);
   double lots = CalcLot(dir, entry, slDist);
   if(lots <= 0.0)
      return;
   double sl = NormPrice(dir > 0 ? entry - slDist : entry + slDist);
   double tp = 0.0;
   if(InpTpAtr > 0.0)
      tp = NormPrice(dir > 0 ? entry + InpTpAtr * atr : entry - InpTpAtr * atr);
   bool ok = (dir > 0) ? g_trade.Buy(lots, _Symbol, 0.0, sl, tp, "BTC Scalper")
                       : g_trade.Sell(lots, _Symbol, 0.0, sl, tp, "BTC Scalper");
   if(ok && (g_trade.ResultRetcode() == TRADE_RETCODE_DONE || g_trade.ResultRetcode() == TRADE_RETCODE_PLACED))
     {
      g_tradesToday++;
      g_lastLot = lots;
      GlobalVariableSet(GVName("trades"), (double)g_tradesToday);
      PrintFormat("BTC Scalper: %s %.2f Lot @ %.2f, SL %.2f", (dir > 0 ? "KAUF" : "VERKAUF"), lots, entry, sl);
     }
   else
      PrintFormat("BTC Scalper: Order abgelehnt - %d %s", g_trade.ResultRetcode(), g_trade.ResultRetcodeDescription());
  }

//+------------------------------------------------------------------+
//| panel                                                            |
//+------------------------------------------------------------------+
void ShowPanel(const double atr, const bool inTrade)
  {
   double eq = AccountInfoDouble(ACCOUNT_EQUITY);
   double steps = (InpEquityPerStep > 0.0) ? MathMax(1.0, MathFloor(eq / InpEquityPerStep)) : 1.0;
   bool demo = (AccountInfoInteger(ACCOUNT_TRADE_MODE) == ACCOUNT_TRADE_MODE_DEMO);
   string s = StringFormat("BTC Trail Scalper v1.00   %s\n", demo ? "[DEMO]" : "[ECHTGELD]");
   s += StringFormat("Status : %s\n", inTrade ? "IM TRADE (Stop zieht nach)" : g_reason);
   s += StringFormat("Konto  : %.2f %s   Heute %+.2f\n", eq, AccountInfoString(ACCOUNT_CURRENCY), eq - g_dayStartEq);
   s += StringFormat("Lot    : naechster ca. %.2f (pro %.0f Kontostand %.2f)\n", NormLot(InpStartLot * steps), InpEquityPerStep, InpStartLot);
   s += StringFormat("Markt  : ATR(M1) %.2f   Spread %.2f\n", atr, SymbolInfoDouble(_Symbol, SYMBOL_ASK) - SymbolInfoDouble(_Symbol, SYMBOL_BID));
   s += StringFormat("Heute  : %d Trades   Tageslimit %s\n", g_tradesToday, g_dayLocked ? "ERREICHT" : "ok");
   Comment(s);
  }

//+------------------------------------------------------------------+
//| events                                                           |
//+------------------------------------------------------------------+
int OnInit()
  {
   if(InpStartLot <= 0.0 || InpSlAtr <= 0.0 || InpAtrPeriod < 1 || InpBreakoutBars < 2)
     {
      Print("BTC Scalper: Einstellungen ungueltig.");
      return(INIT_PARAMETERS_INCORRECT);
     }
   string sym = _Symbol;
   StringToUpper(sym);
   if(StringFind(sym, "BTC") < 0 && StringFind(sym, "XBT") < 0 && StringFind(sym, "BITCOIN") < 0)
      Print("BTC Scalper: WARNUNG - dieser Bot ist fuer Bitcoin gedacht, das Symbol ist ", _Symbol);
   g_hATR = iATR(_Symbol, PERIOD_M1, InpAtrPeriod);
   g_hEMA = (InpTrendEma > 0) ? iMA(_Symbol, PERIOD_M5, InpTrendEma, 0, MODE_EMA, PRICE_CLOSE) : INVALID_HANDLE;
   if(g_hATR == INVALID_HANDLE || (InpTrendEma > 0 && g_hEMA == INVALID_HANDLE))
     {
      Print("BTC Scalper: Indikatoren konnten nicht erstellt werden.");
      return(INIT_FAILED);
     }
   g_trade.SetExpertMagicNumber(InpMagic);
   g_trade.SetDeviationInPoints(500);
   g_trade.SetTypeFillingBySymbol(_Symbol);
   g_dayKey = 0;
   g_reason = "startet";
   UpdateDay();
   EventSetTimer(5);
   PrintFormat("BTC Scalper gestartet auf %s. Mindest-Lot %.2f, Lot-Schritt %.2f.", _Symbol,
               SymbolInfoDouble(_Symbol, SYMBOL_VOLUME_MIN), SymbolInfoDouble(_Symbol, SYMBOL_VOLUME_STEP));
   return(INIT_SUCCEEDED);
  }

void OnDeinit(const int reason)
  {
   EventKillTimer();
   Comment("");
   if(g_hATR != INVALID_HANDLE)
      IndicatorRelease(g_hATR);
   if(g_hEMA != INVALID_HANDLE)
      IndicatorRelease(g_hEMA);
  }

void OnTimer()
  {
   GlobalVariableSet(GVName("day"), (double)g_dayKey);
   GlobalVariableSet(GVName("dayEq"), g_dayStartEq);
   GlobalVariableSet(GVName("trades"), (double)g_tradesToday);
  }

void OnTick()
  {
   UpdateDay();
   double atr = 0.0;
   if(!GetAtr(atr))
     {
      g_reason = "wartet auf Kursdaten";
      ShowPanel(0.0, false);
      return;
     }
   ulong ticket = 0;
   bool inTrade = HasPosition(ticket);
   if(inTrade)
     {
      if(TradingAllowed())
         ManagePosition(ticket, atr);
      ShowPanel(atr, true);
      return;
     }

   datetime bar = iTime(_Symbol, PERIOD_M1, 0);
   bool newBar = (bar != g_lastBar);
   if(newBar)
      g_lastBar = bar;

   if(!TradingAllowed())
     {
      ShowPanel(atr, false);
      return;
     }
   if(g_dayLocked)
     {
      g_reason = StringFormat("Tagesverlust-Limit %.0f%% erreicht - Pause bis morgen", InpDailyLossPercent);
      ShowPanel(atr, false);
      return;
     }
   if(AccountInfoDouble(ACCOUNT_EQUITY) < InpMinEquity)
     {
      g_reason = StringFormat("Kontostand unter %.2f - Handel gestoppt", InpMinEquity);
      ShowPanel(atr, false);
      return;
     }
   // remember the bar of the last exit for the cooldown
   if(HistorySelect(TimeCurrent() - 3600, TimeCurrent() + 60))
     {
      for(int i = HistoryDealsTotal() - 1; i >= 0; i--)
        {
         ulong d = HistoryDealGetTicket(i);
         if(d == 0 || HistoryDealGetInteger(d, DEAL_MAGIC) != InpMagic || HistoryDealGetString(d, DEAL_SYMBOL) != _Symbol)
            continue;
         if(HistoryDealGetInteger(d, DEAL_ENTRY) == DEAL_ENTRY_OUT)
           {
            datetime tExit = (datetime)HistoryDealGetInteger(d, DEAL_TIME);
            g_lastExitBar = (datetime)((long)tExit - (long)tExit % 60);
            break;
           }
        }
     }
   if(g_lastExitBar > 0 && (long)bar - (long)g_lastExitBar < (long)InpCooldownBars * 60)
     {
      g_reason = "kurze Pause nach dem letzten Trade";
      ShowPanel(atr, false);
      return;
     }
   if(newBar)
      TryEntry(atr);
   ShowPanel(atr, false);
  }
//+------------------------------------------------------------------+
