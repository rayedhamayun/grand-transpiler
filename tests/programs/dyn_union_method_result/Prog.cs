using System;

class Parser
{
    public dynamic parse(string text)
    {
        if (text == "one")
        {
            return 1;
        }
        if (text == "two")
        {
            return 2;
        }
        return text;
    }
}

public class Prog
{
    public static void run()
    {
        Parser p = new Parser();
        Console.WriteLine(p.parse("one"));
        Console.WriteLine(p.parse("two"));
        Console.WriteLine(p.parse("many"));
    }
}
