using System;

public class Prog
{
    static int cost(dynamic v)
    {
        if (v == null)
        {
            return 0;
        }
        if (v is string)
        {
            return v.Length * 10;
        }
        return v * 100;
    }

    public static void run()
    {
        int total = 0;
        dynamic v = null;
        total += cost(v);
        v = "abc";
        total += cost(v);
        v = 2;
        total += cost(v);
        Console.WriteLine(total);
        Console.WriteLine(cost(null) + cost("") + cost(1));
    }
}
