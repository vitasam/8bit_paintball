/* sound.h - game sounds (platforms/mpf2/sound.s), callable from C (cc65)
 *
 * Built-in speaker at $C030 (confirmed 2026-11-27). Each call stops the
 * program while the sound plays.
 */
#ifndef SOUND_H
#define SOUND_H

void snd_click(void);   /* step: one click, normal volume */
void snd_shot(void);    /* shot: quiet falling sweep, 0.11 s */
void snd_hit(void);     /* hit: quiet hiss, 0.24 s */

#endif
