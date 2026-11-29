using System;

public class Prog
{
    public static void run()
    {
        dynamic n = 1234;
        dynamic a = "" + n;
        dynamic b = n + "";
        dynamic c = n + 1 + "!";
        dynamic d = "!" + n + 1;
        Console.WriteLine(a + " " + b + " " + c + " " + d);
        Console.WriteLine(a.Length + b.Length + c.Length + d.Length);
        Console.WriteLine(a == b ? "equal" : "different");
    }
}
