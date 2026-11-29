using System;

public class Prog
{
    static dynamic counter = 0;
    static dynamic log = "";

    static void bump(dynamic by)
    {
        counter += by;
        log = log + "+" + by;
    }

    public static void run()
    {
        bump(2);
        bump(5);
        bump(1);
        Console.WriteLine(counter);
        Console.WriteLine(log);
    }
}
