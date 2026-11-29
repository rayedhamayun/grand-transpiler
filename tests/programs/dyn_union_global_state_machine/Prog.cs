using System;

class Point
{
    public int x;
    public int y;

    public Point(int x, int y)
    {
        this.x = x;
        this.y = y;
    }

    public int sum()
    {
        return x + y;
    }
}

public class Prog
{
    static dynamic state = 0;

    static void step()
    {
        if (state is int)
        {
            state = state < 2 ? state + 1 : (dynamic)"done";
        }
        else if (state is Point)
        {
            state.x = state.x + 1;
        }
        else if (state == "done")
        {
            state = new Point(1, 1);
        }
    }

    static string show()
    {
        if (state is int)
        {
            return "count " + state;
        }
        if (state is string)
        {
            return "word " + state;
        }
        return "point " + state.sum();
    }

    public static void run()
    {
        for (int i = 0; i < 6; i++)
        {
            step();
            Console.WriteLine(show());
        }
    }
}
