/* 
 * File:   timer.h
 * Author: AndreSchoeman
 *
 * Created on 31 May 2023, 10:34 AM
 */

#ifndef TIMER_H
#define	TIMER_H

#ifdef	__cplusplus
extern "C" {
#endif

extern volatile bool ten_ms_flag;
extern volatile bool hundred_ms_flag;
extern volatile bool one_second_flag;    
    
extern void Timer_TCB0_Init(void);



#ifdef	__cplusplus
}
#endif

#endif	/* TIMER_H */

