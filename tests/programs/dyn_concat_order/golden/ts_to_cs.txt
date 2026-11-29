using System;

public class Prog
{
    public static void run()
    {
        dynamic one = 1;
        dynamic two = 2;
        dynamic a = "a";
        Console.WriteLine(one + two + a);
        Console.WriteLine(a + one + two);
        Console.WriteLine(a + (one + two));
    }
}
