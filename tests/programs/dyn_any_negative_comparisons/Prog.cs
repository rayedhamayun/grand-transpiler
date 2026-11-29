using System;

public class Prog
{
    static string band(dynamic v)
    {
        if (v < -3)
        {
            return "very low";
        }
        if (-v > 0)
        {
            return "low";
        }
        if (v <= 0)
        {
            return "zero";
        }
        return v >= 10 ? "high" : "mid";
    }

    public static void run()
    {
        dynamic v = -8;
        while (v <= 12)
        {
            Console.WriteLine(v + " " + band(v));
            v = v + 4;
        }
        dynamic w = -(-5);
        Console.WriteLine(band(w) + " " + band(-w));
    }
}
