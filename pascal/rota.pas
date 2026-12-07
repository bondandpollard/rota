PROGRAM ROTA (INPUT,OUTPUT);

USES Crt;

CONST
    n=5;        {change this if MORE staff required to fill rota during week}
TYPE
    STAFF=STRING[10];
    SITES=STRING[3];
VAR
    months        :PACKED ARRAY[1..12] OF CHAR  = ('J','F','M','A','M','J','J','A','S','O','N','D');
    days_in_month :ARRAY[0..12] OF INTEGER      = (0,31,28,31,30,31,30,31,31,30,31,30,31);
    days          :PACKED ARRAY[0..6] OF CHAR   =('S','M','T','W','T','F','S');
    staff_name    :ARRAY[1..20] OF STAFF;
    site_name     :ARRAY[1..10] OF SITES;
    st_date       :ARRAY[0..2] OF INTEGER;
    end_date      :ARRAY[0..2] OF INTEGER;
    cur_date      :ARRAY[0..2] OF INTEGER;
    visit         :ARRAY[1..10,0..6] OF INTEGER;
    rota_array    :ARRAY[1..10,0..6] OF INTEGER;
    hd            :ARRAY[1..10] OF INTEGER;
    bank_hol      :ARRAY[1..8,0..2] OF INTEGER;
    num_sites,num_staff,day,num_bh :INTEGER;
    ly,start,end_of_term,error :BOOLEAN;
    f_ident :TEXT;
    ask :CHAR;

PROCEDURE get_rota;
VAR
    a,b,n :INTEGER;
BEGIN
    n:=0;
    FOR a:=1 TO num_sites DO
    BEGIN
        FOR b:=1 TO 5 DO
        BEGIN
            IF visit[a][b]>0 THEN
            BEGIN
                IF a=1 THEN
                    rota_array[a][b]:=n+b
                ELSE IF a=2 THEN
                    rota_array[a][b]:=rota_array[1][1]
                ELSE IF a=3 THEN
                    rota_array[a][b]:=rota_array[1][3]
                ELSE IF a=4 THEN
                    rota_array[a][b]:=rota_array[1][2]
                ELSE IF a=5 THEN
                    rota_array[a][b]:=rota_array[1][4];
            END
            ELSE
                rota_array[a][b]:=0;
        END; {b}
    END; {a}
END; {get_rota}

PROCEDURE get_hd;
VAR
    a,b :INTEGER;
    v_am,v_pm :BOOLEAN;
BEGIN
    FOR a:=1 TO num_sites DO
    BEGIN
        hd[a]:=0;
        v_am:=FALSE; v_pm:=FALSE;
        FOR b:=1 TO 5 DO
        BEGIN
            IF visit[a][b]=1 THEN v_am:=TRUE;
            IF visit[a][b]=2 THEN v_pm:=TRUE;
            IF visit[a][b]=3 THEN
            BEGIN
                v_am:=TRUE;
                v_pm:=TRUE;
            END;
        END; {b}
        IF (v_am=TRUE) AND (v_pm=FALSE) THEN
            hd[a]:=1;
        IF (v_am=FALSE) AND (v_pm=TRUE) THEN
            hd[a]:=2;
        IF (v_am=TRUE) AND (v_pm=TRUE) THEN
            hd[a]:=3;
    END; {a}
END; {get_hd}

PROCEDURE when_visit;
VAR
    a,b,c,d :INTEGER;
    ask :CHAR;
BEGIN
    FOR a:=1 TO num_sites DO
    BEGIN
        WRITELN(site_name[a]);
        FOR b:=1 TO 5 DO
        BEGIN
            c:=0; d:=0;
            WRITE('Visit on ',days[b],' (Y/N) ? ');
            READLN(ask);
            IF (ask='Y') OR (ask='y') THEN
            BEGIN
                WRITE('Visit AM (Y/N) ? ');
                READLN(ask);
                IF (ask='Y') OR (ask='y') THEN c:=1;
                WRITE('Visit PM (Y/N) ? ');
                READLN(ask);
                IF (ask='Y') OR (ask='y') THEN d:=2;
            END;
            visit[a][b]:=c+d;
        END; {b}
    END; {a}
    get_rota;
    get_hd;
END; {when_visit}

PROCEDURE get_staff;
VAR
    l,len :INTEGER;
BEGIN
    WRITELN('Enter staff names (8 letters or less) -');
    FOR l:=1 TO num_staff DO
    BEGIN
        REPEAT
            WRITE(l,' ');
            READLN(staff_name[l]);
            len:=LENGTH(staff_name[l]);
        UNTIL (len>0) AND (len<=8);
    END; {l}
END; {get_staff}

PROCEDURE get_sites;
VAR
    l,len :INTEGER;
BEGIN
    WRITELN('Enter site names (3 letters only) -');
    FOR l:=1 TO num_sites DO
    BEGIN
        REPEAT
            WRITE(l,' ');
            READLN(site_name[l]);
            len:=LENGTH(site_name[l]);
        UNTIL (len>0) AND (len<=3);
    END; {l}
END; {get_sites}

PROCEDURE get_bh;
VAR
    l :INTEGER;
BEGIN
    WRITELN('Enter ALL Bank Holidays which occur during term.');
    REPEAT
        WRITE('Enter number of Bank Holidays (0-8): ');
        READLN(num_bh);
    UNTIL (num_bh>=0) AND (num_bh<=8);
    FOR l:=1 TO num_bh DO
    BEGIN
        REPEAT
            WRITELN('Bank Holiday No. ',l);
            WRITE('Day: ');
            READLN(bank_hol[l][0]);
            WRITE('Month: ');
            READLN(bank_hol[l][1]);
            WRITE('Year: ');
            READLN(bank_hol[l][2]);
        UNTIL (bank_hol[l][0]>0) AND (bank_hol[l][0]<=31) AND (bank_hol[l][1]>0) AND (bank_hol[l][1]<=12) AND (bank_hol[l][2]>=84)
        AND (bank_hol[l][2]<=99);
    END;
END; {get_bh}

PROCEDURE get_end;
BEGIN
    WRITELN('Enter date term ends - ');
    WRITE('Day: ');
    READLN(end_date[0]);
    WRITE('Month: ');
    READLN(end_date[1]);
    WRITE('Year: ');
    READLN(end_date[2]);
END; {get_end}

PROCEDURE get_start;
BEGIN
    WRITELN('Enter date term starts - ');
    WRITE('Day: ');
    READLN(st_date[0]);
    WRITE('Month: ');
    READLN(st_date[1]);
    WRITE('Year: ');
    READLN(st_date[2]);
END; {get_start}

PROCEDURE get_data;
VAR
    dates_ok :BOOLEAN;
BEGIN
    dates_ok:=FALSE;
    REPEAT
        REPEAT
            get_start;
        UNTIL (st_date[0]>0) AND (st_date[0]<=31) AND (st_date[1]>0) AND (st_date[1]<=12) AND (st_date[2]>=84) AND (st_date[2]<=99);
        REPEAT
            get_end;
        UNTIL (end_date[0]>0) AND (end_date[0]<=31) AND (end_date[1]>0) AND (end_date[1]<=12) AND (end_date[2]>=84) AND (end_date[2]<=99);
        IF (st_date[2]>end_date[2]) OR ((st_date[2]<=end_date[2]) AND
        (st_date[1]>end_date[1])) OR ((st_date[2]=end_date[2]) AND
        (st_date[1]=end_date[1]) AND (st_date[0]>=end_date[0])) THEN
            dates_ok:=FALSE
        ELSE
            dates_ok:=TRUE;
    UNTIL dates_ok=TRUE;
    get_bh;
    REPEAT
        WRITE('Enter number of sites: ');
        READLN(num_sites);
    UNTIL (num_sites>0) AND (num_sites<=10);
    get_sites;
    REPEAT
        WRITE('Enter number of staff: ');
        READLN(num_staff);
    UNTIL (num_staff>0) AND (num_staff<=20);
    get_staff;
    when_visit;
END; {get_data}

PROCEDURE inc_rota;
VAR
    temp :ARRAY[1..20] OF STAFF;
    l,x :INTEGER;
BEGIN
    FOR l:=1 TO num_staff DO        {store staff names in temporary array}
        temp[l]:=staff_name[l];
    IF num_staff>n THEN             {some spare staff each week}
    BEGIN
        FOR l:=(n+1) TO num_staff DO {put all staff after vth in list at top}
            staff_name[l-n]:=temp[l];
        x:=num_staff-n;
        FOR l:=(x+1) TO num_staff DO {put the rest of the names below}
            staff_name[l]:=temp[l-x];
    END
    ELSE                            {no spare staff}
    BEGIN
        FOR l:=2 TO num_staff DO     {move name at bottom of list to top}
            staff_name[l]:=temp[l-1];
        staff_name[1]:=temp[num_staff];
    END;
END; {inc_rota}

PROCEDURE pr_name(r :INTEGER);
VAR
    a,len :INTEGER;
BEGIN
    IF r<=num_staff THEN
    BEGIN
        WRITE(f_ident,staff_name[r]);
        len:=LENGTH(staff_name[r]);
        FOR a:=len TO 8 DO
            WRITE(f_ident,' ');        {pad name}
    END
    ELSE
    BEGIN
        WRITELN('Value out of range , r=',r);
        error:=TRUE;
    END;
END; {pr_name}

PROCEDURE chk_rota;
VAR
    a,r :INTEGER;
BEGIN
    FOR a:=1 TO num_sites DO
    BEGIN
        IF rota_array[a][day]=0 THEN
        BEGIN
            IF hd[a]<3 THEN
                WRITE(f_ident,'         ')
            ELSE
                WRITE(f_ident,'                  ');
        END
        ELSE
        BEGIN
            r:=rota_array[a][day];
            IF hd[a]<3 THEN
                pr_name(r)
            ELSE
            BEGIN
                pr_name(r);
                pr_name(r);
            END;
        END;
    END; {a}
    WRITELN(f_ident);
END; {chk_rota}

PROCEDURE head;
VAR
    a,l :INTEGER;
BEGIN
    FOR l:=1 TO 6 DO
        WRITE(f_ident,' ');
    FOR a:=1 TO num_sites DO
    BEGIN
        IF hd[a]=1 THEN
            WRITE(f_ident,' ',site_name[a],' (am)');
        IF hd[a]=2 THEN
            WRITE(f_ident,' ',site_name[a],' (pm)');
        IF hd[a]=3 THEN
            WRITE(f_ident,' ',site_name[a],' (am) ',site_name[a],' (pm)');
    END; {a}
    WRITELN(f_ident);
END; {head}

PROCEDURE line;
VAR
    l,m :INTEGER;
BEGIN
    WRITELN(f_ident);
    FOR l:=1 TO 7 DO
        WRITE(f_ident,' ');
    FOR m:=1 TO num_sites DO
    BEGIN
        IF hd[m]>0 THEN
        BEGIN
            IF hd[m]<3 THEN
                WRITE(f_ident,'---------')
            ELSE
                WRITE(f_ident,'------------------');
        END;
    END;
    WRITELN(f_ident);
END; {line}

PROCEDURE print;
BEGIN
    IF (day=1) OR (start=TRUE) THEN      {if mon or start of term}
        head;
    WRITE(f_ident,cur_date[0]:2,' ');
    WRITE(f_ident,days[day],' ');
    IF (day=1) OR (cur_date[0]=1)       {if mon or start of month}
    THEN
        WRITE(f_ident,months[cur_date[1]],' ')
    ELSE
        WRITE(f_ident,'  ');
    chk_rota;
    IF day=5 THEN
        line;
END; {print}

PROCEDURE calc;
VAR
    a,b,c,d,l,m :INTEGER;
    flag_bh :BOOLEAN;
BEGIN
    a:=cur_date[2]-84;
    IF a MOD 4=0 THEN
        ly:=TRUE
    ELSE
        ly:=FALSE;
    IF ly=TRUE THEN
        b:=a DIV 4
    ELSE
        b:=(a DIV 4)+1;
    c:=(a+b)-1;
    d:=0;
    FOR l:=0 TO cur_date[1]-1 DO
        d:=d+days_in_month[l];
    IF (cur_date[1]>=3) AND (ly=TRUE) THEN
        d:=d+1;
    day:=(c+d+cur_date[0]) MOD 7;
    IF (day=1) AND (start=FALSE) THEN    {if mon and not start date}
        inc_rota;
    flag_bh:=FALSE;
    FOR m:=1 TO num_bh DO
    BEGIN
        IF (cur_date[0]=bank_hol[m][0]) AND (cur_date[1]=bank_hol[m][1])
        AND (cur_date[2]=bank_hol[m][2]) THEN
            flag_bh:=TRUE;
    END;
    IF (flag_bh=FALSE) AND (day>0) AND (day<6) THEN
        print
    ELSE IF flag_bh=TRUE THEN
    BEGIN
        IF day=1 THEN                   {mon}
            head;
        WRITE(f_ident,cur_date[0],' ');
        WRITE(f_ident,days[day],' ');
        IF (day=1) OR (cur_date[0]=1) THEN   {mon or 1st day month}
            WRITE(f_ident,months[cur_date[1]],' ')
        ELSE
            WRITE(f_ident,'  ');
        WRITE(f_ident,'BANK HOLIDAY');
        WRITELN(f_ident);
        IF day=5 THEN                   {fri}
            line;
    END;
    cur_date[0]:=cur_date[0]+1;
    IF (ly=TRUE) AND (cur_date[1]=2) AND (cur_date[0]=29) THEN
        {allow 29/2 if Leap Year}
    ELSE
    BEGIN
        IF cur_date[0]>days_in_month[cur_date[1]] THEN
        BEGIN
            cur_date[0]:=1;
            cur_date[1]:=cur_date[1]+1;
            IF cur_date[1]>12 THEN
            BEGIN
                cur_date[1]:=1;
                cur_date[2]:=cur_date[2]+1;
                IF cur_date[2]>99 THEN
                    cur_date[2]:=0;
            END;
        END;
    END;
END; {calc}

PROCEDURE check;
BEGIN
    IF ((cur_date[0]=end_date[0]) AND (cur_date[1]=end_date[1]) AND
    (cur_date[2]=end_date[2])) THEN
        end_of_term:=TRUE
    ELSE
        end_of_term:=FALSE;
END; {check}

PROCEDURE out_rota;
VAR
    a :INTEGER;
    title :STRING[30];
BEGIN
    REPEAT
        WRITE('Enter title of rota: ');
        READLN(title);
    UNTIL (LENGTH(title)>0) AND (LENGTH(title)<=30);
    WRITELN('ADVISORY.DATA IS OPEN');
    ASSIGN(f_ident,'ADVISORY.DATA');
    REWRITE(f_ident);
    WRITELN(f_ident,title);
    WRITELN(f_ident,' ');        {condensed on}
    FOR a:=0 TO 2 DO
        cur_date[a]:=st_date[a];
    start:=TRUE; end_of_term:=FALSE; error:=FALSE;
    REPEAT
        calc;
        start:=FALSE;       {1st day of term passed}
        check;
    UNTIL (end_of_term=TRUE) OR (error=TRUE);
    IF error=FALSE THEN
        calc;       {to print last day of term}
    WRITELN(f_ident,' ');        {condensed off}
    CLOSE(f_ident);
    WRITELN('ADVISORY.DATA IS CLOSED');
END; {out_rota}

BEGIN {main}
    REPEAT
        CLRSCR;
        WRITELN('Welcome to ROTA, by Ian Bond.'); WRITELN;
        get_data;
        out_rota;
        WRITE('Re-enter rota (Y/N) (Type Y to lose current rota) ? ');
        READLN(ask);
    UNTIL (ask<>'Y') AND (ask<>'y');
END.
