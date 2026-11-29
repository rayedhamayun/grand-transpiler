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
    static dynamic find(dynamic list, int wanted)
    {
        while (list != null)
        {
            if (list.value == wanted)
            {
                return list;
            }
            list = list.next;
        }
        return null;
    }

    static string report(dynamic list, int wanted)
    {
        dynamic hit = find(list, wanted);
        if (hit != null)
        {
            return "found " + hit.value + (hit.next != null ? " before " + hit.next.value : " at the end");
        }
        return "no " + wanted;
    }

    public static void run()
    {
        dynamic list = new Node(1, new Node(2, new Node(3, null)));
        Console.WriteLine(report(list, 2));
        Console.WriteLine(report(list, 3));
        Console.WriteLine(report(list, 7));
    }
}
