using System;

public class Prog
{
    static dynamic exec(dynamic cmd, dynamic arg)
    {
        if (cmd == "add")
        {
            return arg + 1;
        }
        if (cmd == "neg")
        {
            return -arg;
        }
        if (cmd == "say")
        {
            return "said " + arg;
        }
        return null;
    }

    static string show(dynamic r)
    {
        return r == null ? "unknown" : "" + r;
    }

    public static void run()
    {
        Console.WriteLine(show(exec("add", 4)));
        Console.WriteLine(show(exec("neg", 4)));
        Console.WriteLine(show(exec("say", 4)));
        Console.WriteLine(show(exec("jump", 4)));
        dynamic r = exec("add", exec("neg", 10));
        Console.WriteLine(show(r));
    }
}
