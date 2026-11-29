class Partner {
    String name;
    Object other = null;

    Partner(String name) {
        this.name = name;
    }

    void pair(Object p) {
        other = p;
        ((Partner) p).other = this;
    }

    String describe() {
        return name + " & " + (other == null ? "nobody" : ((Partner) other).name);
    }
}

public class Prog {
    public static void run() {
        Partner a = new Partner("ann");
        Partner b = new Partner("bob");
        System.out.println(a.describe());
        a.pair(b);
        System.out.println(a.describe());
        System.out.println(b.describe());
        System.out.println(((Partner) ((Partner) ((Partner) a.other).other).other).name);
    }
}
