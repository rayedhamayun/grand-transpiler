public class Prog {
    public static void run() {
        Object n = 1234;
        Object a = "" + n;
        Object b = n + "";
        Object c = (Integer) n + 1 + "!";
        Object d = "!" + n + 1;
        System.out.println(a + " " + b + " " + c + " " + d);
        System.out.println(((String) a).length() + ((String) b).length() + ((String) c).length() + ((String) d).length());
        System.out.println(a.equals(b) ? "equal" : "different");
    }
}
