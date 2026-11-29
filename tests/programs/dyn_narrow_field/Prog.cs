using System;

class Box
{
    public dynamic content = 4;

    public string describe()
    {
        if (content is int)
        {
            return "holds " + (content * 2);
        }
        return "holds something else";
    }
}

public class Prog
{
    public static void run()
    {
        Box box = new Box();
        Console.WriteLine(box.describe());
        box.content = false;
        Console.WriteLine(box.describe());
    }
}
