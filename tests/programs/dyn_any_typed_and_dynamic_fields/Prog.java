class Entry {
    String key;
    Object value;

    Entry(Object key, int value) {
        this.key = (String) key;
        this.value = value;
    }

    void bump(Object by) {
        value = (Integer) value + (Integer) by;
    }
}

public class Prog {
    public static void run() {
        Object k = "apples";
        Entry e = new Entry(k, 3);
        e.bump(4);
        System.out.println(e.key + "=" + e.value);
        Entry f = new Entry(e.key + "!", (Integer) e.value * 2);
        f.bump(e.value);
        System.out.println(f.key + "=" + f.value + " " + f.key.length());
    }
}
