using System;

public class Prog
{
    public static void run()
    {
        dynamic a = -7;
        dynamic b = 3;
        Console.WriteLine(a % b);
        Console.WriteLine(a * b);
        Console.WriteLine(-a - b);
        Console.WriteLine(a / b);
        Console.WriteLine(a < -b ? "less" : "not less");
    }
}
