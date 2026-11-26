using System;

public class Prog
{
    static string show(dynamic value)
    {
        return "[" + value + "]";
    }

    static dynamic bump(dynamic value)
    {
        return value + 1;
    }

    public static void run()
    {
        dynamic item = 41;
        Console.WriteLine(show(item));
        item = bump(item);
        Console.WriteLine(item);
        item = "forty";
        Console.WriteLine(show(item));
        item = bump(item);
        Console.WriteLine(item);
        if (item == "forty1")
        {
            Console.WriteLine("text now");
        }

        dynamic flag = 0;
        if (flag == 1)
        {
            Console.WriteLine("never");
        }
        flag = "set";
        if (flag == "set")
        {
            Console.WriteLine("truthy " + flag);
        }
    }
}
