public class Prog {
    static String parity(Object v) {
        return (Integer) v % 2 == 0 ? "even" : "odd";
    }

    public static void run() {
        Object values = -7;
        Object v = values;
        String line = "";
        while ((Integer) v < 8) {
            line = line + v + ":" + ((Integer) v % 3) + ":" + parity(v) + " ";
            v = (Integer) v + 3;
        }
        System.out.println(line);
        Object big = 100;
        System.out.println((Integer) big % 7 + " " + (-(Integer) big % 7) + " " + ((Integer) big % -7));
    }
}
