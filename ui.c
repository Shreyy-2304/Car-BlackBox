#include <xc.h>
#include "ui.h"
#include "clcd.h"
#include "keypad.h"
#include "timer.h"
#include "events.h"
#include "log.h"
#include "ds1307.h"

/* ---------- settings ---------- */
#define LOGIN_IDLE_MS    3000     /* no key in login for 3 s: back to dashboard */
#define MENU_IDLE_MS     5000     /* no key in main menu for 5 s: logout */
#define MAX_TRIES        3
#define LOCK_SECONDS     900      /* 15 minutes */
#define ARROW            0x7E     /* right arrow in the LCD ROM. Use '>' if it looks wrong */
#define MENU_ITEMS       3        /* 3 = VIEW LOG, SET TIME, DOWNLOAD LOG. Use 2 for the spec only */

static const char password[4] = {'U', 'U', 'D', 'D'};   /* U = UP key, D = DOWN key */

/* ---------- screens ---------- */
typedef enum
{
    SCR_DASHBOARD,
    SCR_LOGIN,
    SCR_MENU,
    SCR_VIEWLOG,
    SCR_SETTIME,
    SCR_MESSAGE
} screen_t;

static screen_t screen = SCR_DASHBOARD;
static unsigned char redraw = 1;       /* 1 = draw the screen from the start */
static unsigned int  mark = 0;         /* time of the last key or screen change (ms) */

/* dashboard */
static unsigned char last_ss = 255;
static unsigned char last_speed = 255;

/* login */
static char          entered[4];
static unsigned char pw_count = 0;
static unsigned char tries = 0;
static unsigned char locked = 0;
static unsigned int  lock_start = 0;   /* seconds */

/* main menu */
static unsigned char sel = 0;          /* 0 = VIEW LOG, 1 = SET TIME */

/* message screen */
static const char *msg1;
static const char *msg2;
static unsigned int msg_ms = 0;
static screen_t msg_next = SCR_DASHBOARD;

/* view log */
static unsigned char log_idx = 0;

/* set time (values are normal numbers, not BCD) */
static unsigned char st_hh, st_mm, st_ss;
static unsigned char field = 0;        /* 0 = seconds, 1 = minutes, 2 = hours */
static unsigned char blink_on = 1;
static unsigned int  blink_mark = 0;

/* ---------- small helpers ---------- */
static void go(screen_t s)
{
    screen = s;
    redraw = 1;
    mark = get_ticks();
}

static unsigned int since(unsigned int t)
{
    return get_ticks() - t;
}

static void show_msg(const char *a, const char *b, unsigned int ms, screen_t next)
{
    msg1 = a;
    msg2 = b;
    msg_ms = ms;
    msg_next = next;
    go(SCR_MESSAGE);
}

static unsigned char is_locked(void)
{
    if (locked && (unsigned int)(get_seconds() - lock_start) >= LOCK_SECONDS)
    {
        locked = 0;                 /* 15 minutes are over */
        tries = 0;
    }
    return locked;
}

static unsigned char bcd_to_dec(unsigned char b)
{
    return (unsigned char)((b >> 4) * 10 + (b & 0x0F));
}

static unsigned char dec_to_bcd(unsigned char d)
{
    return (unsigned char)(((d / 10) << 4) | (d % 10));
}

static const char *item_name(unsigned char i)
{
    if (i == 0)
        return "VIEW LOG";
    if (i == 1)
        return "SET TIME";
    return "DOWNLOAD LOG";
}

/* draws two menu rows. The arrow shows the selected item */
static void draw_menu(void)
{
    unsigned char top = (sel >= 2) ? (sel - 1) : 0;

    clcd_clear();
    clcd_print(item_name(top), LINE1(2));
    clcd_print(item_name(top + 1), LINE2(2));
    clcd_putch((sel == top) ? ARROW : ' ', LINE1(0));
    clcd_putch((sel == top + 1) ? ARROW : ' ', LINE2(0));
}

/* draws HH:MM:SS (BCD values) at the start of line 2 */
static void draw_time(unsigned char hh, unsigned char mm, unsigned char ss)
{
    char t[9];

    t[0] = (hh >> 4) + '0';
    t[1] = (hh & 0x0F) + '0';
    t[2] = ':';
    t[3] = (mm >> 4) + '0';
    t[4] = (mm & 0x0F) + '0';
    t[5] = ':';
    t[6] = (ss >> 4) + '0';
    t[7] = (ss & 0x0F) + '0';
    t[8] = '\0';
    clcd_print(t, LINE2(0));
}

/* draws one log record: header on line 1, record on line 2 */
static void draw_log(unsigned char idx)
{
    unsigned char rec[REC_SIZE];
    char t[17];

    if (log_count() == 0)
    {
        clcd_print("NO LOGS", LINE1(0));
        return;
    }

    log_read(idx, rec);

    t[0]  = idx + '0';
    t[1]  = ' ';
    t[2]  = (rec[2] >> 4) + '0';
    t[3]  = (rec[2] & 0x0F) + '0';
    t[4]  = ':';
    t[5]  = (rec[3] >> 4) + '0';
    t[6]  = (rec[3] & 0x0F) + '0';
    t[7]  = ':';
    t[8]  = (rec[4] >> 4) + '0';
    t[9]  = (rec[4] & 0x0F) + '0';
    t[10] = ' ';
    t[11] = rec[0];
    t[12] = rec[1];
    t[13] = ' ';
    t[14] = (rec[5] / 10) + '0';
    t[15] = (rec[5] % 10) + '0';
    t[16] = '\0';

    clcd_print("# TIME     E  SP", LINE1(0));
    clcd_print(t, LINE2(0));
}

/* draws the time being set. The selected field is blanked when blink_on is 0 */
static void draw_settime(void)
{
    char t[9];

    t[0] = (st_hh / 10) + '0';
    t[1] = (st_hh % 10) + '0';
    t[2] = ':';
    t[3] = (st_mm / 10) + '0';
    t[4] = (st_mm % 10) + '0';
    t[5] = ':';
    t[6] = (st_ss / 10) + '0';
    t[7] = (st_ss % 10) + '0';
    t[8] = '\0';

    if (!blink_on)
    {
        if (field == 2)
        {
            t[0] = ' ';
            t[1] = ' ';
        }
        else if (field == 1)
        {
            t[3] = ' ';
            t[4] = ' ';
        }
        else
        {
            t[6] = ' ';
            t[7] = ' ';
        }
    }
    clcd_print(t, LINE2(4));
}

void init_ui(void)
{
    screen = SCR_DASHBOARD;
    redraw = 1;
    mark = get_ticks();
}

/* ---------- the screen state machine ---------- */
void ui_run(unsigned char key, unsigned char new_event,
            unsigned char hh, unsigned char mm, unsigned char ss,
            unsigned char speed)
{
    unsigned char ok;
    unsigned char i;
    unsigned char n;

    switch (screen)
    {
        /* ---------------- default screen ---------------- */
        case SCR_DASHBOARD:
            if (redraw)
            {
                redraw = 0;
                clcd_clear();
                clcd_print("TIME      E  SP", LINE1(0));
                clcd_print(latest_event(), LINE2(9));
                last_ss = 255;                  /* force the time and speed to draw */
                last_speed = 255;
            }

            if (ss != last_ss)
            {
                last_ss = ss;
                draw_time(hh, mm, ss);
            }

            if (speed != last_speed)
            {
                last_speed = speed;
                clcd_putch((speed / 10) + '0', LINE2(13));
                clcd_putch((speed % 10) + '0', LINE2(14));
            }

            if (new_event)
            {
                clcd_print(latest_event(), LINE2(9));
            }

            if (key != KEY_NONE)                /* any UP or DOWN press */
            {
                if (is_locked())
                    show_msg("LOGIN LOCKED", "TRY LATER", 1500, SCR_DASHBOARD);
                else
                    go(SCR_LOGIN);
            }
            break;

        /* ---------------- login screen ---------------- */
        case SCR_LOGIN:
            if (redraw)
            {
                redraw = 0;
                pw_count = 0;
                clcd_clear();
                clcd_print("ENTER PASSWORD", LINE1(0));
            }
            else if (key == KEY_UP_SHORT || key == KEY_DOWN_SHORT)
            {
                entered[pw_count] = (key == KEY_UP_SHORT) ? 'U' : 'D';
                clcd_putch('*', LINE2(6 + pw_count));
                pw_count++;
                mark = get_ticks();

                if (pw_count == 4)
                {
                    ok = 1;
                    for (i = 0; i < 4; i++)
                    {
                        if (entered[i] != password[i])
                            ok = 0;
                    }

                    if (ok)
                    {
                        tries = 0;
                        sel = 0;
                        go(SCR_MENU);
                    }
                    else
                    {
                        tries++;
                        if (tries >= MAX_TRIES)
                        {
                            locked = 1;
                            lock_start = get_seconds();
                            show_msg("WRONG PASSWORD", "TRY AFTER 15 MIN", 2000, SCR_DASHBOARD);
                        }
                        else
                        {
                            show_msg("WRONG PASSWORD", "TRY AGAIN", 1000, SCR_LOGIN);
                        }
                    }
                }
            }
            else if (key != KEY_NONE)           /* a long press is ignored here */
            {
                mark = get_ticks();
            }
            else if (since(mark) >= LOGIN_IDLE_MS)
            {
                go(SCR_DASHBOARD);              /* pause of 3 seconds */
            }
            break;

        /* ---------------- main menu ---------------- */
        case SCR_MENU:
            if (redraw)
            {
                redraw = 0;
                draw_menu();
            }
            else if (key != KEY_NONE)
            {
                mark = get_ticks();

                if (key == KEY_UP_SHORT)            /* move the arrow up */
                {
                    if (sel > 0)
                        sel--;
                    draw_menu();
                }
                else if (key == KEY_DOWN_SHORT)     /* move the arrow down */
                {
                    if (sel < (MENU_ITEMS - 1))
                        sel++;
                    draw_menu();
                }
                else if (key == KEY_UP_LONG)        /* enter the selected item */
                {
                    if (sel == 0)
                    {
                        go(SCR_VIEWLOG);
                    }
                    else if (sel == 1)
                    {
                        go(SCR_SETTIME);
                    }
                    else
                    {
                        log_download();             /* send the log to the terminal */
                        show_msg("LOG SENT", "TO TERMINAL", 1500, SCR_MENU);
                    }
                }
                else                                /* KEY_DOWN_LONG: logout */
                {
                    go(SCR_DASHBOARD);
                }
            }
            else if (since(mark) >= MENU_IDLE_MS)
            {
                go(SCR_DASHBOARD);                  /* idle: logout */
            }
            break;

        /* ---------------- view log ---------------- */
        case SCR_VIEWLOG:
            if (redraw)
            {
                redraw = 0;
                log_idx = 0;
                clcd_clear();
                draw_log(log_idx);
            }
            else if (key == KEY_UP_SHORT)           /* previous entry */
            {
                n = log_count();
                if (n)
                    log_idx = (log_idx == 0) ? (n - 1) : (log_idx - 1);
                draw_log(log_idx);
            }
            else if (key == KEY_DOWN_SHORT)         /* next entry */
            {
                n = log_count();
                if (n)
                    log_idx = (log_idx + 1) % n;
                draw_log(log_idx);
            }
            else if (key == KEY_UP_LONG)
            {
                go(SCR_MENU);
            }
            else if (key == KEY_DOWN_LONG)
            {
                go(SCR_DASHBOARD);
            }
            else if (new_event)                     /* the log is live while viewing */
            {
                draw_log(log_idx);
            }
            break;

        /* ---------------- set time ---------------- */
        case SCR_SETTIME:
            if (redraw)
            {
                redraw = 0;
                clcd_clear();
                clcd_print("HH:MM:SS", LINE1(4));
                st_hh = bcd_to_dec(hh);
                st_mm = bcd_to_dec(mm);
                st_ss = bcd_to_dec(ss);
                field = 0;                          /* seconds blink first */
                blink_on = 1;
                blink_mark = get_ticks();
                draw_settime();
            }
            else if (key == KEY_UP_SHORT)           /* add 1 to the selected field */
            {
                if (field == 0)
                {
                    if (++st_ss > 59) st_ss = 0;
                }
                else if (field == 1)
                {
                    if (++st_mm > 59) st_mm = 0;
                }
                else
                {
                    if (++st_hh > 23) st_hh = 0;
                }
                blink_on = 1;
                blink_mark = get_ticks();
                draw_settime();
            }
            else if (key == KEY_DOWN_SHORT)         /* choose the next field */
            {
                field = (field + 1) % 3;
                blink_on = 1;
                blink_mark = get_ticks();
                draw_settime();
            }
            else if (key == KEY_UP_LONG)            /* save and go back */
            {
                ds1307_write_time(dec_to_bcd(st_hh), dec_to_bcd(st_mm), dec_to_bcd(st_ss));
                go(SCR_MENU);
            }
            else if (since(blink_mark) >= 500)      /* blink every 500 ms */
            {
                blink_on = !blink_on;
                blink_mark = get_ticks();
                draw_settime();
            }
            break;

        /* ---------------- short message ---------------- */
        case SCR_MESSAGE:
            if (redraw)
            {
                redraw = 0;
                clcd_clear();
                clcd_print(msg1, LINE1(0));
                clcd_print(msg2, LINE2(0));
            }
            else if (since(mark) >= msg_ms)
            {
                go(msg_next);
            }
            break;
    }
}