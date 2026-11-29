public class Prog {
    static int cost(Object v) {
        if (v == null) {
            return 0;
        }
        if (v instanceof String) {
            return ((String) v).length() * 10;
        }
        return (Integer) v * 100;
    }

    public static void run() {
        int total = 0;
        Object v = null;
        total += cost(v);
        v = "abc";
        total += cost(v);
        v = 2;
        total += cost(v);
        System.out.println(total);
        System.out.println(cost(null) + cost("") + cost(1));
    }
}
