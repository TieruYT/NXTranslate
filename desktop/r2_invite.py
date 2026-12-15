"""Print a private, short-lived upload link for a new incoming object. Requires boto3."""
import argparse
import os
import re
import secrets


def invite(account,bucket,access,secret,region=""):
    import boto3
    from botocore.config import Config
    if not re.fullmatch(r"[a-f0-9]{32}",account) or region not in ("","eu","fedramp"):
        raise ValueError("Check the R2 account ID and jurisdiction")
    if not re.fullmatch(r"[a-z0-9][a-z0-9-]{1,61}[a-z0-9]",bucket):
        raise ValueError("Check the private bucket name")
    if not access or not secret:
        raise ValueError("Set NXT_R2_ACCESS_KEY_ID and NXT_R2_SECRET_ACCESS_KEY")
    suffix=("."+region) if region else ""
    client=boto3.client("s3",endpoint_url=f"https://{account}{suffix}.r2.cloudflarestorage.com",
        region_name="auto",aws_access_key_id=access,aws_secret_access_key=secret,
        config=Config(signature_version="s3v4",s3={"addressing_style":"path"}))
    return client.generate_presigned_url("put_object",Params={
        "Bucket":bucket,"Key":"incoming/"+secrets.token_hex(16)+".submission.zip",
        "ContentType":"application/zip"},ExpiresIn=900,HttpMethod="PUT")


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("account")
    parser.add_argument("bucket")
    parser.add_argument("--jurisdiction",choices=("eu","fedramp"),default="")
    args=parser.parse_args()
    print(invite(args.account,args.bucket,os.getenv("NXT_R2_ACCESS_KEY_ID"),
                 os.getenv("NXT_R2_SECRET_ACCESS_KEY"),args.jurisdiction))
