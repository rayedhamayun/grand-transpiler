using System;

public class Prog
{
    static int score(dynamic v)
    {
        if (v is bool)
        {
            return v ? 100 : -100;
        }
        return v * 10;
    }

    public static void run()
    {
        dynamic v = true;
        int total = score(v);
        v = 3;
        total += score(v);
        v = false;
        total += score(v);
        v = -1;
        total += score(v);
        Console.WriteLine(total);
        Console.WriteLine(score(7) + " " + score(true));
    }
}
