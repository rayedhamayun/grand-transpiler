using System;

class Counter
{
    public int count = 0;
    public string label;
    public bool active = true;

    public Counter(string label)
    {
        this.label = label;
    }

    public void Add(int amount)
    {
        count += amount;
        if (count > 10)
        {
            active = false;
        }
    }

    public int Next()
    {
        count++;
        return count;
    }

    public string Describe()
    {
        return label + "=" + count + (active ? "" : " (full)");
    }
}

class Pair
{
    public Counter first;
    public Counter second;

    public Pair(Counter first, Counter second)
    {
        this.first = first;
        this.second = second;
    }

    public int Total() => first.count + second.count;

    public Counter Larger()
    {
        return first.count >= second.count ? first : second;
    }
}

class Point
{
    public int x;
    public int y;

    public Point Move(int dx, int dy)
    {
        Point moved = new Point();
        moved.x = x + dx;
        moved.y = y + dy;
        return moved;
    }
}

public class Prog
{
    static Counter shared = new Counter("shared");

    static void Fill(Counter c, int times)
    {
        for (int i = 0; i < times; i++)
        {
            c.Add(i);
        }
    }

    public static void run()
    {
        Counter a = new Counter("a");
        Counter b = new Counter("b");
        a.Add(3);
        b.Next();
        b.Next();
        Fill(b, 5);
        Console.WriteLine(a.Describe());
        Console.WriteLine(b.Describe());
        Pair pair = new Pair(a, b);
        Console.WriteLine(pair.Total());
        Console.WriteLine(pair.Larger().label);
        Counter alias = a;
        alias.Add(1);
        Console.WriteLine(a.count);
        Console.WriteLine(alias == a ? "same" : "different");
        Console.WriteLine(a == b ? "same" : "different");
        shared.Add(2);
        Console.WriteLine(shared.Describe());
        Point p = new Point().Move(2, 3).Move(1, 1);
        Console.WriteLine(p.x + "," + p.y);
    }
}
