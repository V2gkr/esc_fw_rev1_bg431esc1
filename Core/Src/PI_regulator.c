/*
 * PI_regulator.c
 *
 *  Created on: 3 Feb 2026
 *      Author: vhrysenk
 */

//calculate
#define current_out_margin 1; //granicy wyjscia regulatora prądu
#define speed_out_margin 1.5; //granicy wyjscia regulatora prędkości
#define sample_time 1/5000; //jedyna +- normalna możliwość importu parametru który nie jest częścią struktur a musi być użyty w funkcji

float *speed_ref; //referencja zadanej prędkości ( wartość nominalna domyślnie podczas inicjalizacji)
float speed_out = 0; //wyjście regulatora prędkości
float current_out = 0; //wyjście regulatora prądu

typedef struct {
  float Int_prev; //obecna wartość całki
  float Int_pres; //poprzednia iteracja wartości całki
  float Int_out; //dodano dla zapisywania gdzieś w pamięci wyniku całki dla testu na ujemny wynik
  unsigned char Int_block; //odpowiada tylko i wyłącznie za logikę elementu mnożenia przed częścią całkującą
} Integrator_struct;

typedef struct {
  float k; //wzmocnienie całego regulatora
  float T; //czas podwajania
  float low_lim; //niska granica saturacji
  float high_lim; //wysoka granica saturacji
  float *input_signal; //sygnał wejściowy (amperomierz lub miernik prędkości silnika), w postaci wskaznika , bo to nie dziala z normalną wartością jeśli używam stepu na wejściu (dbg) , prawdopodobnie coś się dzieje na etapie kompilacji
  float output; //dane wyjściowe po obliczeniu i sprawdzeniu na saturacje
  Integrator_struct integrator; // struktura integratora dla każdego z regulatorów
  unsigned char saturation_flag;
} PI_regulator_struct;

PI_regulator_struct CurrentReg = { 0 };
PI_regulator_struct SpeedReg = { 0 }; //deklaracja zerowych struktur

/** @brief funkcja obliczenia struktury regulatora */
float PI_regulator(PI_regulator_struct *Reg_typedef, float reference) {
//
  float input_ki = (reference - (*Reg_typedef->input_signal)) * Reg_typedef->k;
  if (!Reg_typedef->integrator.Int_block) {
    Reg_typedef->integrator.Int_pres += Reg_typedef->integrator.Int_prev;
  } //w przypadku blokowania całki - blokowane są dalsze obliczenia

  Reg_typedef->integrator.Int_prev = input_ki * sample_time; //aktualizacja wejścia całki
  Reg_typedef->integrator.Int_out = Reg_typedef->integrator.Int_pres/ Reg_typedef->T; //obliczenia całki

  Reg_typedef->output = input_ki + Reg_typedef->integrator.Int_out; //wyjście regulatora

  //negative test
  if ((input_ki * Reg_typedef->integrator.Int_out) <= 0) {
    Reg_typedef->integrator.Int_block = 0; //jesli wynik mnozenia ujemny - rozblokuje calke - bo bedzie to logiczna 1 w schemacie blokowym
  }

  //limit test
  if (Reg_typedef->output > Reg_typedef->high_lim) {
    Reg_typedef->integrator.Int_block = 1;
    return Reg_typedef->high_lim;
  } else if (Reg_typedef->output < Reg_typedef->low_lim) {
    Reg_typedef->integrator.Int_block = 1;
    return Reg_typedef->low_lim;
  } else {
    Reg_typedef->integrator.Int_block = 0;
    return Reg_typedef->output;
  }

}

void PI_regulators_Init(void){
  //speed_ref=(double*)&InputSignal(0,2);//ParamRealData(5,0);

  //regulator prądu
  //CurrentReg.k=ParamRealData(2,0);
  //CurrentReg.T=ParamRealData(3,0);
  CurrentReg.low_lim=-current_out_margin;
  CurrentReg.high_lim=current_out_margin;
  //CurrentReg.input_signal=(double*)&InputSignal(0,1);
  //konfiguracja calkującej części regulatora
  CurrentReg.integrator.Int_prev=0;
  CurrentReg.integrator.Int_pres=0;
  CurrentReg.integrator.Int_block=0;


  //regulator prędkości
  //SpeedReg.k=ParamRealData(1,0);
  //SpeedReg.T=ParamRealData(0,0);
  //SpeedReg.low_lim=-ParamRealData(4,0)*speed_out_margin;
 // SpeedReg.high_lim=ParamRealData(4,0)*speed_out_margin;
  //SpeedReg.input_signal=(double*)&InputSignal(0,0);
  //konfiguracja calkującej części regulatora
  SpeedReg.integrator.Int_prev=0;
  SpeedReg.integrator.Int_pres=0;
  SpeedReg.integrator.Int_block=0;

  speed_out=PI_regulator(&SpeedReg,*speed_ref);
  current_out=PI_regulator(&CurrentReg,speed_out);
}
