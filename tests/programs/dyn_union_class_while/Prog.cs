using System;

class Countdown
{
    public int left;

    public Countdown(int left)
    {
        this.left = left;
    }

    public dynamic next()
    {
        if (left == 0)
        {
            return "liftoff";
        }
        return new Countdown(left - 1);
    }
}

public class Prog
{
    public static void run()
    {
        dynamic cur = new Countdown(3);
        while (cur is Countdown)
        {
            Console.WriteLine("t-" + cur.left);
            cur = cur.next();
        }
        Console.WriteLine(cur);
    }
}
