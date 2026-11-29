using System;

class Node
{
    public int value;
    public dynamic next;

    public Node(int value, dynamic next)
    {
        this.value = value;
        this.next = next;
    }
}

public class Prog
{
    static dynamic build(int n)
    {
        if (n == 0)
        {
            return null;
        }
        return new Node(n, build(n - 1));
    }

    static int total(dynamic list)
    {
        if (list == null)
        {
            return 0;
        }
        return list.value + total(list.next);
    }

    static string render(dynamic list)
    {
        return list == null ? "." : list.value + ">" + render(list.next);
    }

    public static void run()
    {
        dynamic list = build(4);
        Console.WriteLine(total(list));
        Console.WriteLine(render(list));
        Console.WriteLine(render(build(0)));
        Console.WriteLine(total(build(10)));
    }
}
