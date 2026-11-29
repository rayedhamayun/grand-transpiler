class Stats {
    Object hits = 0;
    Object label = "s";
}

public class Prog {
    public static void run() {
        Stats o = new Stats();
        o.hits = (Integer) o.hits + 1;
        o.hits = (Integer) o.hits + 1;
        o.hits = (Integer) o.hits + 5;
        o.hits = (Integer) o.hits - 1;
        o.label = (String) o.label + o.hits;
        System.out.println(o.hits);
        System.out.println(o.label);
        Stats t = new Stats();
        t.hits = (Integer) t.hits + 10;
        t.hits = (Integer) t.hits * 3;
        System.out.println((Integer) t.hits + (Integer) o.hits);
    }
}
