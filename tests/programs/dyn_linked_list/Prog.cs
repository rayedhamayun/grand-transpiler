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
    static int total(dynamic head)
    {
        int sum = 0;
        dynamic node = head;
        while (node != null)
        {
            sum = sum + node.value;
            node = node.next;
        }
        return sum;
    }

    public static void run()
    {
        Node list = new Node(1, new Node(2, new Node(3, null)));
        Console.WriteLine(total(list));
        Console.WriteLine(total(null));
    }
}
