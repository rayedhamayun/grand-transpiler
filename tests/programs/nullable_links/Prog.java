class Person {
    String name;
    Person manager;

    Person(String name, Person manager) {
        this.name = name;
        this.manager = manager;
    }

    String chain() {
        return manager == null ? name : name + " > " + manager.chain();
    }

    int depth() {
        int d = 0;
        for (Person m = manager; m != null; m = m.manager) {
            d++;
        }
        return d;
    }
}

public class Prog {
    static Person boss(Person p) {
        Person top = p;
        while (top.manager != null) {
            top = top.manager;
        }
        return top;
    }

    static Person commonManager(Person a, Person b) {
        for (Person x = a.manager; x != null; x = x.manager) {
            for (Person y = b.manager; y != null; y = y.manager) {
                if (x == y) {
                    return x;
                }
            }
        }
        return null;
    }

    public static void run() {
        Person ceo = new Person("ceo", null);
        Person vp = new Person("vp", ceo);
        Person lead = new Person("lead", vp);
        Person dev = new Person("dev", lead);
        Person ops = new Person("ops", vp);
        Person loner = new Person("loner", null);
        System.out.println(dev.chain() + " (" + dev.depth() + ")");
        System.out.println(boss(ops).name + " " + boss(loner).name);
        Person c = commonManager(dev, ops);
        System.out.println(c == null ? "none" : c.name);
        Person d = commonManager(dev, loner);
        System.out.println(d == null ? "none" : d.name);
        lead.manager = null;
        System.out.println(dev.chain() + " " + boss(dev).name);
    }
}
