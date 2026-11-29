public class Prog {
    static int score(Object v) {
        if (v instanceof Boolean) {
            return (Boolean) v ? 100 : -100;
        }
        return (Integer) v * 10;
    }

    public static void run() {
        Object v = true;
        int total = score(v);
        v = 3;
        total += score(v);
        v = false;
        total += score(v);
        v = -1;
        total += score(v);
        System.out.println(total);
        System.out.println(score(7) + " " + score(true));
    }
}
