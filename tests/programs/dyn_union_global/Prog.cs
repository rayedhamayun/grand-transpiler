using System;

public class Prog
{
    static dynamic status = 0;

    static void setStatus(dynamic value)
    {
        status = value;
    }

    static string describe()
    {
        return "status " + status;
    }

    public static void run()
    {
        Console.WriteLine(describe());
        setStatus("ready");
        Console.WriteLine(describe());
        setStatus(3);
        Console.WriteLine(describe());
    }
}
