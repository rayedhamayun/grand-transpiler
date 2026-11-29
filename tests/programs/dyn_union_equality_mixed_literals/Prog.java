public class Prog {
    static String check(Object v) {
        String out = "";
        out = out + (v.equals("3") ? "S" : "-");
        out = out + (v.equals(3) ? "N" : "-");
        out = out + (!v.equals("x") ? "!x" : "x");
        return out;
    }

    public static void run() {
        Object v = 3;
        System.out.println(check(v));
        v = "3";
        System.out.println(check(v));
        v = "x";
        System.out.println(check(v));
        v = 4;
        System.out.println(check(v));
    }
}
