public class Prog {
    static String band(Object v) {
        int n = (Integer) v;
        if (n < -3) {
            return "very low";
        }
        if (-n > 0) {
            return "low";
        }
        if (n <= 0) {
            return "zero";
        }
        return n >= 10 ? "high" : "mid";
    }

    public static void run() {
        Object v = -8;
        while ((Integer) v <= 12) {
            System.out.println(v + " " + band(v));
            v = (Integer) v + 4;
        }
        Object w = -(-5);
        System.out.println(band(w) + " " + band(-(Integer) w));
    }
}
