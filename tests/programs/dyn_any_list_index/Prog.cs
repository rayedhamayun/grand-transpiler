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
    static dynamic at(dynamic list, dynamic index)
    {
        dynamic i = 0;
        while (list != null && i < index)
        {
            list = list.next;
            i++;
        }
        return list == null ? -1 : list.value;
    }

    public static void run()
    {
        dynamic list = new Node(10, new Node(20, new Node(30, null)));
        dynamic i = 0;
        string line = "";
        while (i < 5)
        {
            line = line + at(list, i) + " ";
            i = i + 1;
        }
        Console.WriteLine(line);
        Console.WriteLine(at(list, 1) + at(list, 2));
    }
}
