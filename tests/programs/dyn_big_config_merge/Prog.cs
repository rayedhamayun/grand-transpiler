using System;

class Setting
{
    public string key;
    public dynamic value;
    public Setting next = null;

    public Setting(string key, dynamic value)
    {
        this.key = key;
        this.value = value;
    }
}

class Section
{
    public Setting first = null;
    public int count = 0;

    public Setting find(string key)
    {
        Setting s = first;
        while (s != null)
        {
            if (s.key == key)
            {
                return s;
            }
            s = s.next;
        }
        return null;
    }

    public Section put(string key, dynamic value)
    {
        Setting found = find(key);
        if (found != null)
        {
            found.value = value;
            return this;
        }
        Setting setting = new Setting(key, value);
        if (first == null)
        {
            first = setting;
        }
        else
        {
            Setting last = first;
            while (last.next != null)
            {
                last = last.next;
            }
            last.next = setting;
        }
        count++;
        return this;
    }
}

class Path
{
    public string key;
    public Path next;

    public Path(string key, Path next)
    {
        this.key = key;
        this.next = next;
    }
}

public class Prog
{
    static dynamic lookup(dynamic v, Path path)
    {
        if (path == null)
        {
            return v;
        }
        if (!(v is Section))
        {
            return null;
        }
        Setting found = v.find(path.key);
        if (found == null)
        {
            return null;
        }
        return lookup(found.value, path.next);
    }

    static dynamic getOr(dynamic v, Path path, dynamic fallback)
    {
        dynamic found = lookup(v, path);
        return found == null ? fallback : found;
    }

    static Section merge(Section basis, Section over)
    {
        Section result = new Section();
        Setting s = basis.first;
        while (s != null)
        {
            result.put(s.key, s.value);
            s = s.next;
        }
        Setting o = over.first;
        while (o != null)
        {
            Setting existing = result.find(o.key);
            dynamic value = o.value;
            if (existing != null && existing.value is Section && value is Section)
            {
                existing.value = merge(existing.value, value);
            }
            else
            {
                result.put(o.key, value);
            }
            o = o.next;
        }
        return result;
    }

    static int dump(Section section, string indent)
    {
        int lines = 0;
        Setting s = section.first;
        while (s != null)
        {
            dynamic v = s.value;
            if (v is Section)
            {
                Console.WriteLine(indent + s.key + ":");
                lines += 1 + dump(v, indent + "  ");
            }
            else
            {
                Console.WriteLine(indent + s.key + " = " + v);
                lines++;
            }
            s = s.next;
        }
        return lines;
    }

    static string show(dynamic v)
    {
        return v is Section ? "[section]" : "" + v;
    }

    static Path path2(string a, string b)
    {
        return new Path(a, new Path(b, null));
    }

    public static void run()
    {
        Section basis = new Section().put("name", "app").put("server", new Section().put("host", "localhost").put("port", 80)).put("debug", 0);
        Section over = new Section().put("server", new Section().put("port", 8080).put("tls", "on")).put("debug", 1).put("extra", new Section().put("mode", "fast"));
        Section merged = merge(basis, over);
        Console.WriteLine(dump(merged, "") + " lines");
        Console.WriteLine(getOr(merged, path2("server", "port"), -1) + 1);
        Console.WriteLine(show(getOr(merged, path2("server", "missing"), "n/a")));
        Console.WriteLine(getOr(merged, new Path("debug", null), 0) + 10);
        Console.WriteLine(show(getOr(merged, path2("name", "x"), "not a section")));
        Console.WriteLine(show(getOr(basis, path2("server", "port"), -1)) + " " + merged.count + " " + basis.count);
    }
}
