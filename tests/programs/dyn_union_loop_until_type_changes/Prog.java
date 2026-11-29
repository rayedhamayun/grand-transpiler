public class Prog {
    public static void run() {
        Object v = 0;
        int steps = 0;
        while (v instanceof Integer) {
            int n = (Integer) v;
            v = n > 3 ? (Object) ("done after " + n) : n + 1;
            steps++;
        }
        System.out.println(v + " in " + steps);
        Object w = "start";
        while (w instanceof String) {
            String s = (String) w;
            w = s.length() > 7 ? (Object) s.length() : s + "+";
        }
        System.out.println((Integer) w * 2);
    }
}
