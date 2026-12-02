//+------------------------------------------------------------------+
//| trivial_ea.mq5 - throughput benchmark for mt5sim (reads the tick)  |
//+------------------------------------------------------------------+
#property strict
input int InpDummy = 1; // unused

double g_sum = 0.0;
long   g_ticks = 0;

int OnInit()
  {
   return(INIT_SUCCEEDED);
  }

void OnDeinit(const int reason)
  {
   PrintFormat("trivial_ea: %I64d ticks, checksum %.2f", g_ticks, g_sum);
  }

void OnTick()
  {
   MqlTick t;
   if(!SymbolInfoTick(_Symbol, t))
      return;
   g_sum += t.ask - t.bid;
   g_ticks++;
  }
