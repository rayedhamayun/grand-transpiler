using System;

class JPair
{
    public string key;
    public dynamic value;
    public dynamic next;

    public JPair(string key, dynamic value, dynamic next)
    {
        this.key = key;
        this.value = value;
        this.next = next;
    }
}

class JObject
{
    public dynamic first = null;
    public int size = 0;

    public JObject set(string key, dynamic value)
    {
        dynamic p = first;
        while (p != null)
        {
            if (p.key == key)
            {
                p.value = value;
                return this;
            }
            p = p.next;
        }
        first = new JPair(key, value, first);
        size++;
        return this;
    }

    public dynamic get(string key)
    {
        dynamic p = first;
        while (p != null)
        {
            if (p.key == key)
            {
                return p.value;
            }
            p = p.next;
        }
        return null;
    }
}

class Cell
{
    public dynamic value;
    public dynamic next = null;

    public Cell(dynamic value)
    {
        this.value = value;
    }
}

class JList
{
    public dynamic head = null;
    public dynamic tail = null;
    public int length = 0;

    public JList push(dynamic value)
    {
        Cell cell = new Cell(value);
        if (tail == null)
        {
            head = cell;
        }
        else
        {
            tail.next = cell;
        }
        tail = cell;
        length++;
        return this;
    }
}

public class Prog
{
    static string serialize(dynamic v)
    {
        if (v == null)
        {
            return "null";
        }
        if (v is int)
        {
            return "" + v;
        }
        if (v is string)
        {
            return "\"" + v + "\"";
        }
        if (v is JList)
        {
            string out_ = "[";
            dynamic c = v.head;
            while (c != null)
            {
                out_ = out_ + serialize(c.value);
                c = c.next;
                if (c != null)
                {
                    out_ = out_ + ",";
                }
            }
            return out_ + "]";
        }
        string text = "{";
        dynamic p = v.first;
        while (p != null)
        {
            text = text + "\"" + p.key + "\":" + serialize(p.value);
            p = p.next;
            if (p != null)
            {
                text = text + ",";
            }
        }
        return text + "}";
    }

    static int sumNumbers(dynamic v)
    {
        if (v is int)
        {
            return v;
        }
        int total = 0;
        if (v is JList)
        {
            dynamic c = v.head;
            while (c != null)
            {
                total += sumNumbers(c.value);
                c = c.next;
            }
        }
        else if (v is JObject)
        {
            dynamic p = v.first;
            while (p != null)
            {
                total += sumNumbers(p.value);
                p = p.next;
            }
        }
        return total;
    }

    static int depth(dynamic v)
    {
        int best = 0;
        if (v is JList)
        {
            dynamic c = v.head;
            while (c != null)
            {
                int d = depth(c.value);
                if (d > best)
                {
                    best = d;
                }
                c = c.next;
            }
            return best + 1;
        }
        if (v is JObject)
        {
            dynamic p = v.first;
            while (p != null)
            {
                int d = depth(p.value);
                if (d > best)
                {
                    best = d;
                }
                p = p.next;
            }
            return best + 1;
        }
        return 0;
    }

    public static void run()
    {
        JList scores = new JList().push(90).push(72).push(85);
        JObject user = new JObject().set("name", "ada").set("age", 36).set("scores", scores);
        JObject doc = new JObject().set("version", 2).set("user", user).set("tags", new JList().push("x").push("y")).set("extra", null);
        Console.WriteLine(serialize(doc));
        Console.WriteLine(sumNumbers(doc) + " " + depth(doc));
        user.set("age", 37);
        scores.push(100);
        Console.WriteLine(serialize(doc.get("user")));
        Console.WriteLine(sumNumbers(doc.get("user")) + " " + ((JList)user.get("scores")).length);
        dynamic missing = doc.get("nope");
        Console.WriteLine(missing == null ? "missing" : "found");
        Console.WriteLine(serialize(doc.get("tags")) + " " + doc.size + " " + user.size);
    }
}
