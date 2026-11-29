using System;

public class Prog
{
    static dynamic nickname = null;

    static string greeting()
    {
        return nickname == null ? "hello stranger" : "hello " + nickname;
    }

    public static void run()
    {
        Console.WriteLine(greeting());
        nickname = "sam";
        Console.WriteLine(greeting());
    }
}
