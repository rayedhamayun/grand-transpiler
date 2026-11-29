using System;

public class Prog
{
    static string parity(dynamic v)
    {
        return v % 2 == 0 ? "even" : "odd";
    }

    public static void run()
    {
        dynamic values = -7;
        dynamic v = values;
        string line = "";
        while (v < 8)
        {
            line = line + v + ":" + (v % 3) + ":" + parity(v) + " ";
            v = v + 3;
        }
        Console.WriteLine(line);
        dynamic big = 100;
        Console.WriteLine(big % 7 + " " + (-big % 7) + " " + (big % -7));
    }
}
