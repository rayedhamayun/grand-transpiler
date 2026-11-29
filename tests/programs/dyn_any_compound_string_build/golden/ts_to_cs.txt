using System;

public class Prog
{
    public static void run()
    {
        dynamic s = "";
        for (int i = 1; i <= 4; i++)
        {
            s += i;
            s += i < 4 ? "," : ";";
        }
        Console.WriteLine(s);
        dynamic n = 2;
        s += n * 3;
        s += "-" + n;
        Console.WriteLine(s + " " + s.Length);
    }
}
